#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

#define SCREEN_CENTER_X 64
#define SCREEN_CENTER_Y 32

#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32

#define SCREENSAVER_PARTICLE_COUNT 130
#define PARTICLE_SPEED 0.05
#define PARTICLE_SPIN 3 //degrees in which the particle will spin on a given frame

#define SIGNAL_TIMEOUT 20 //after this many blank messages in a row, the screen will go blank

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void print(String str[], int row, int col, bool clear_screen, bool show);
void print(String str[], int row, int col, bool clear_screen);
void print(String str[], int row, int col);
void print(String str[]);

//for taking information sent from the computer and displaying the right thing with the right font size, etc
void process_data(int type, String data);

String fromComputer;
unsigned int numBlankMessages = 0; //keeping track of how many blank messages the computer sends in a row

float cpuGraph[(int)(SCREEN_WIDTH/2)];
int cpuGraphSize = sizeof(cpuGraph) / sizeof(cpuGraph[0]);

void updateGpuGraph(int nextValue); //this allows the whole gpu temperature graph to update dynamically
float gpuTempGraph[(int)(SCREEN_WIDTH/2)];
int gpuTemps[(int)(SCREEN_WIDTH/2)]; //to keep updating the whole graph once the min or max temperature is changed
int gpuTempGraphSize = sizeof(gpuTempGraph) / sizeof(gpuTempGraph[0]);
unsigned int gpuTempF = 0; //for converting C to F

//screensaver variables
float ParticlePositions[SCREENSAVER_PARTICLE_COUNT][2];
void initParticles();
void updateParticles();

//variables used by the program to help process the data
String temp;
String temp2;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(50);

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }

  // Show initial display buffer contents on the screen --
  // the library initializes this with an Adafruit splash screen.
  display.display();
  delay(2000); // Pause for 2 seconds

  // Clear the buffer
  display.clearDisplay();
  display.display();

  //set text settings
  display.setTextSize(1);      // Normal 1:1 pixel scale
  display.setTextColor(SSD1306_WHITE); // Draw white text
  //display.setCursor(0,SCREEN_HEIGHT / 2);
  display.cp437(true);         // Use full 256 char 'Code Page 437' font

  initParticles(); //for the screen saver
}




void loop() {
  // put your main code here, to run repeatedly:
  
  fromComputer = Serial.readString();
  if(fromComputer == "") {
    if(numBlankMessages >= SIGNAL_TIMEOUT)
      print(""); //clear screen
    else
      numBlankMessages++; //continue to wait for a signal
  }
  else {
    numBlankMessages = 0;
    process_data(((String)fromComputer[0]).toInt(), fromComputer.substring(1));
  }
}

void process_data(int type, String data) {
  switch(type)
  {
    case 0:
      //CLOCK MODE------------------------------------------------------------------------------------------------------------------------------------------------
      display.setTextSize(2);
      temp = (String)data[0] + (String)data[1];

      if(temp.toInt() > 12) {
        //replace the first two numbers of the clock with the same number, just minus 12
        data = data.substring(2);
        data = ((String)(temp.toInt()-12)) + data;
        
        print(data, (SCREEN_WIDTH/2)-((data.length()-1)*7), (SCREEN_HEIGHT/2)-15, true, false);
        print("PM", (SCREEN_WIDTH/2)-((2)*7), (SCREEN_HEIGHT/2)+6, false); //write on to the preexisting buffer rather than clear the information just printed
      }
      else {
        if(temp.toInt() < 10) {
          data = data.substring(1);

          if(temp.toInt() == 0) {
            data = data.substring(1); //chop off the extra zero
            data = "12" + data; //12AM instead of 0AM
          }
        }
        
        print(data, (SCREEN_WIDTH/2)-((data.length()-1)*7), (SCREEN_HEIGHT/2)-15, true, false); //the spacing here is kinda weird, if someone want's to figure out the actual math for centering text on this screen, go ahead. If not, I'm going to stick to eyeballing the result
        print("AM", (SCREEN_WIDTH/2)-((2)*7), (SCREEN_HEIGHT/2)+6, false);
      }
      break;

    case 1:
      //TASK MANAGER------------------------------------------------------------------------------------------------------------------------------------------------
      print(data+(String)((char)248) + "C"); //add a degree sign at the end for the gpu temp

      //TODO: add a picture to the screen to make it look pretty
      break;

    case 2:
      //CPU GRAPH------------------------------------------------------------------------------------------------------------------------------------------------

      //record the new incoming data
      for(int i=1; i<cpuGraphSize; i++) {
        //shift all of the current values over by 1
        cpuGraph[i-1] = cpuGraph[i];
      }
      cpuGraph[cpuGraphSize-1] = data.toFloat();
      
      //draw and display the graph
      display.clearDisplay();
      for(int i=0; i<cpuGraphSize-1; i++){
        display.drawLine(i*2, SCREEN_HEIGHT-(int)(SCREEN_HEIGHT*cpuGraph[i]), (i*2)+2, SCREEN_HEIGHT-(int)(SCREEN_HEIGHT*cpuGraph[i+1]), SSD1306_WHITE);
      }

      display.setTextSize(2);
      print((String)((int)(data.toFloat() * 100)) + "%", 20, 10, false, true);
      break;

    case 3:
      //GPU TEMP GRAPH------------------------------------------------------------------------------------------------------------------------------------------------
      updateGpuGraph(data.toInt());
      
      //draw and display the graph
      display.clearDisplay();
      for(int i=0; i<gpuTempGraphSize-2; i++){
        display.drawLine(i*2, SCREEN_HEIGHT-(int)(SCREEN_HEIGHT*gpuTempGraph[i]), (i*2)+2, (SCREEN_HEIGHT)-(int)(SCREEN_HEIGHT*gpuTempGraph[i+1]), SSD1306_WHITE);
      }

      //print actual temp in both c and f
      display.setTextSize(2);
      print(data + (String)((char)248) + "C", 20, 10, false, false);

      gpuTempF = (data.toInt() * 9/5)+32;
      print(String(gpuTempF) + (String)((char)248) + "F", 20, 30, false, true);
      break;
      
    case 4:
      //screensaver
      updateParticles();
      //delay(10);
      break;
      
    case 5:
      //off
      display.clearDisplay();
      display.display(); //show nothing
      break;
  }

  display.setTextSize(1); //back to default
}

//GPU temperature graph
void updateGpuGraph(int nextValue) 
{
  //shift all values over (only need to shift gpuTemps array since those values determine what's inside of the graph array)
  for(int i=1; i<gpuTempGraphSize; i++) {
    //shift all of the current values over by 1
    gpuTemps[i-1] = gpuTemps[i];
  }

  gpuTemps[gpuTempGraphSize-1] = nextValue;
  
  for(int i=0; i<gpuTempGraphSize; i++) {
    gpuTempGraph[i] = (float)gpuTemps[i] / 100; //convert temperatures to percentages
  }
}



//screensaver stuff
void initParticles()
{
  //initialize all of the particles with random positions
  for(int particle=0; particle<SCREENSAVER_PARTICLE_COUNT; particle++) {
    ParticlePositions[particle][0] = random(0, SCREEN_WIDTH);
    ParticlePositions[particle][1] = random(0, SCREEN_HEIGHT);
  }
}

void updateParticles()
{
  //vector information for calculating particle motion
  float X;
  float Y;
  float vectorLength;
  
  //for each particle
  for(int particle=0; particle<SCREENSAVER_PARTICLE_COUNT; particle++) { 
    //find distance from center (vector of x and y)
    X = SCREEN_CENTER_X - ParticlePositions[particle][0];
    Y = SCREEN_CENTER_Y - ParticlePositions[particle][1];
    
    //normalize vector
    //vectorLength = sqrt((X*X) + (Y*Y));
    //X /= vectorLength;
    //Y /= vectorLength;
    
    //multiply vector by particle movement speed
    X *= PARTICLE_SPEED;
    Y *= PARTICLE_SPEED;
    
    //move particle over
    ParticlePositions[particle][0] += X;
    ParticlePositions[particle][1] += Y;

    //shifting the particles over so that they spin on the way to the center
    X = ParticlePositions[particle][0] - SCREEN_CENTER_X;
    Y = ParticlePositions[particle][1] - SCREEN_CENTER_Y;
    ParticlePositions[particle][0] = SCREEN_CENTER_X + (X*cos(PARTICLE_SPIN*PI/180.0)) - (Y*sin(PARTICLE_SPIN*PI/180.0));
    ParticlePositions[particle][1] = SCREEN_CENTER_Y + (Y*cos(PARTICLE_SPIN*PI/180.0)) + (X*sin(PARTICLE_SPIN*PI/180.0));
    
    //if the particle reaches the center, move particle to random point on screen
    X = SCREEN_CENTER_X - ParticlePositions[particle][0];
    Y = SCREEN_CENTER_Y - ParticlePositions[particle][1];
    if(sqrt((X*X) + (Y*Y)) < 4) {
      ParticlePositions[particle][0] = random(0, SCREEN_WIDTH);
      ParticlePositions[particle][1] = random(0, SCREEN_HEIGHT);
    }
  }

  //draw particles
  display.clearDisplay();
  for(int particle=0; particle<SCREENSAVER_PARTICLE_COUNT; particle++) {
    display.drawPixel(
      (int)ParticlePositions[particle][0],
      (int)ParticlePositions[particle][1],
      SSD1306_WHITE);
  }
  
  display.display();
}


//normal printing
void print(String str, int x, int y, bool clear_screen, bool show) {
  if(clear_screen)
    display.clearDisplay();
  
  display.setCursor(x,y);
  display.println(str);

  if(show)
    display.display();
}

void print(String str, int x, int y, bool clear_screen) {
  if(clear_screen) {
    display.clearDisplay();
  }
  
  display.setCursor(x,y);
  display.println(str);
  display.display();
}

void print(String str, int x, int y) {
  print(str, x, y, true);
}

void print(String str) {
  print(str, 0, 0);
}
