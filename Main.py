import serial
import time
import threading

import pystray
import PIL.Image

from datetime import datetime
import psutil
#import nvidia_smi

running = True
connected = False
mode = "clock" #what display mode is currently activated

#for when the user wants to show gpu information
#nvidia_smi.nvmlInit()
#gpu_access = nvidia_smi.nvmlDeviceGetCount() > 0
gpu_access = False

if gpu_access:
    pass
    #handle = nvidia_smi.nvmlDeviceGetHandleByIndex(0)
else:
    print("No GPU detected! Note: only nvidia GPUs will be detected currently.")

#converting modes to numbers to be sent to the arduino
mode_dict = {
    'clock' :          0,
    'task_manager' :   1,
    'cpu_graph' :      2,
    'temp_monitor' :   3,
    'screensaver' :    4,
    'off' :            5
}

def update_arduino():
    global connected, running

    arduino = serial.Serial(port='COM4', baudrate=115200, timeout=.1)
    connected = True

    while running:
        #reconnect if disconnected for some reason
        if not connected:
            try:
                arduino.open()
                connected = True
                print("Reconnected!")
            except:
                print("Failed to connect!")


        #collect data to be sent to the arduino
        arduino_data = str(mode_dict[mode])

        if mode == 'clock':
            now = datetime.now()

            arduino_data += now.strftime("%H:%M:%S")
        elif mode == 'task_manager':
            #TODO: Disk utilization
            cpu = psutil.cpu_percent(0.5)
            memory = psutil.virtual_memory()[2]

            gpu = 0
            gpu_mem = 0
            gpu_temp = 0

            #only try to get gpu information if it's available
            if gpu_access:
                pass
                '''
                res = nvidia_smi.nvmlDeviceGetUtilizationRates(handle)
                gpu = res.gpu
                gpu_mem = res.memory
                gpu_temp = nvidia_smi.nvmlDeviceGetTemperature(handle, 0)
                '''

            arduino_data += f"CPU: {cpu}%\n"
            arduino_data += f"Memory: {memory}%\n"
            arduino_data += "\n"
            arduino_data += f"GPU: {gpu}%\n"
            arduino_data += f"GPU Memory: {gpu_mem}%\n"
            arduino_data += f"GPU Temp: {gpu_temp}"
        elif mode == 'cpu_graph':
            percent = psutil.cpu_percent(0.5)
            arduino_data+=str(percent/100)
        elif mode == 'temp_monitor':
            gpu_temp = 0
            if gpu_access:
                pass
                #gpu_temp = nvidia_smi.nvmlDeviceGetTemperature(handle, 0)
            arduino_data += str(gpu_temp)
        elif mode == 'screensaver':
            pass #do nothing cuz it's just a screensaver (TODO: screensaver modes/configuration)
        elif mode == 'off':
            pass #do nothing cuz the screen will be turned off



        s = bytes(arduino_data, 'utf-8')
        try:
            arduino.write(s)
            arduino.flush()
            time.sleep(0.1)
        except:
            print("Error writing to arduino! Retrying...")
            arduino.close()
            connected = False

            time.sleep(0.5)
            continue

    arduino.close()
    print("Arduino serial closed")



#start communication with the arduino
arduinoThread = threading.Thread(target=update_arduino)


def clicked(icon, item):
    global mode
    global running, arduinoThread
    
    if str(item) == 'Exit':
        icon.stop()
    elif str(item) == 'Clock Mode':
        mode = 'clock'
    elif str(item) == 'Task Manager':
        mode = 'task_manager'
    elif str(item) == 'CPU Graph':
        mode = 'cpu_graph'
    elif str(item) == 'Temp Monitor':
        mode = 'temp_monitor'
    elif str(item) == 'Discord Mode':
        mode = 'discord'
    elif str(item) == 'Screen Saver':
        mode = 'screensaver'
    elif str(item) == 'Off':
        mode = 'off'


def run():
    global running
    global arduinoThread

    #define the tray control
    img = PIL.Image.open("Icon.png")

    icon = pystray.Icon('HUD', icon=img, menu=pystray.Menu(
        pystray.MenuItem("Set Mode", pystray.Menu(
            pystray.MenuItem("Clock Mode", clicked, radio=True, checked=lambda item : mode =='clock'),
            pystray.MenuItem("Task Manager", clicked, radio=True, checked=lambda item : mode =='task_manager'),
            pystray.MenuItem("CPU Graph", clicked, radio=True, checked=lambda item : mode =='cpu_graph'),
            pystray.MenuItem("Temp Monitor", clicked, radio=True, checked=lambda item : mode =='temp_monitor'),
            pystray.MenuItem("Screen Saver", clicked, radio=True, checked=lambda item : mode =='screensaver'),
            pystray.MenuItem("Off", clicked, radio=True, checked=lambda item : mode =='off')
        )),
        pystray.MenuItem('Exit', clicked)
    ))

    arduinoThread.start()
    icon.run()

    #stopping everything
    print("Stopping...")
    running = False
    arduinoThread.join()
    print("Exited")

if __name__ == '__main__':
    run()