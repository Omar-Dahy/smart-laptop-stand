import serial
import threading
import time
import subprocess

# ================= SERIAL =================
ser = serial.Serial("/dev/ttyUSB0", 115200, timeout=1)

# ================= GLOBAL VARIABLES =================
button_state = "UNKNOWN"
LONG_PRESS_TIME = 5.0  # seconds threshold

# WiFi status tracking
esp_status = "UNKNOWN"
esp_wifi_ssid = ""
esp_wifi_ip = ""
raspberry_connected = False

# ================= SERIAL READING =================
def read_serial():
    global button_state, esp_status, esp_wifi_ssid, esp_wifi_ip
    press_start_time = None
    is_pressed = False

    while True:
        try:
            line = ser.readline().decode().strip()

            if not line:
                continue

            print(f"[ESP] {line}")  # Debug output

            # ===== BUTTON EVENTS =====
            if line.startswith("BTN:"):
                val = line.split(":")[1]

                # BUTTON PRESSED
                if val == "0" and not is_pressed:
                    is_pressed = True
                    press_start_time = time.time()
                    button_state = "PRESSED"
                    send("BUZZER_ON")
                    print("Button: PRESSED")

                # BUTTON RELEASED
                elif val == "1" and is_pressed:
                    is_pressed = False
                    press_duration = time.time() - press_start_time
                    button_state = "RELEASED"
                    send("BUZZER_OFF")

                    # LONG PRESS CHECK
                    if press_duration >= LONG_PRESS_TIME:
                        print(f"Button: LONG PRESS ({press_duration:.2f}s)")
                        send("LONG_PRESS_DETECTED")

                        send("CLEAR")
                        time.sleep(0.2)
                        send("5:Rebooting Raspberry Pi...")
                        time.sleep(0.2)
                        subprocess.run(["sudo", "reboot"])
                    else:
                        print(f"Button: SHORT PRESS ({press_duration:.2f}s)")
                        send("SHORT_PRESS_DETECTED")

            # ===== ESP READY =====
            elif line == "ESP_READY":
                print("ESP32 is ready!")
                time.sleep(1)
                send("GET_WIFI_STATUS")

            # ===== WIFI CREDENTIALS =====
            elif line.startswith("WIFI_CREDENTIALS:"):
                data = line.split(":", 1)[1]
                parts = data.split(",")

                if len(parts) >= 3:
                    esp_wifi_ssid = parts[0]
                    # parts[1] is password - we don't need to store it
                    esp_wifi_ip = parts[2]

                    print(f"WiFi Credentials Received:")
                    print(f"  SSID: {esp_wifi_ssid}")
                    print(f"  IP: {esp_wifi_ip}")

                    # Update display
                    update_status_display()

            # ===== ESP STATUS =====
            elif line.startswith("ESP_STATUS:"):
                status = line.split(":")[1]
                esp_status = status
                print(f"ESP Status: {status}")

                # Update display
                update_status_display()

            # ===== OTHER MESSAGES =====
            else:
                # Handle any other messages from ESP
                pass

        except Exception as e:
            print(f"Serial error: {e}")
            time.sleep(0.1)

# ================= SEND COMMAND =================
def send(cmd):
    """Send command to ESP32 via serial"""
    try:
        ser.write((cmd + "\n").encode())
        time.sleep(0.1)  # small delay to ensure ESP reads properly
    except Exception as e:
        print(f"Error sending command: {e}")

# ================= STATUS DISPLAY UPDATE =================
def update_status_display():
    """Update the TFT display with current status"""
    global esp_status, esp_wifi_ssid, esp_wifi_ip, raspberry_connected

    send("CLEAR")
    time.sleep(0.1)

    send("0:=== System Status ===")

    # ESP Status
    if esp_status == "CONNECTED":
        send("1:ESP: Connected")
        send("2:SSID: " + esp_wifi_ssid[:18])  # Limit length

        # Handle long IP addresses
        if len(esp_wifi_ip) > 18:
            send("3:IP:")
            send("4:" + esp_wifi_ip)
        else:
            send("3:IP: " + esp_wifi_ip)
    elif esp_status == "DISCONNECTED":
        send("1:ESP: Disconnected")
        send("2:AP Mode Active")
    else:
        send("1:ESP: Initializing...")

    # Raspberry Pi Status
    if raspberry_connected:
        send("6:RPi: Connected")
    else:
        send("6:RPi: Starting...")

# ================= RASPBERRY PI STATUS CHECK =================
def check_raspberry_status():
    """Periodically check and update Raspberry Pi status"""
    global raspberry_connected

    while True:
        try:
            # Check if we can get network info
            result = subprocess.run(
                ["hostname", "-I"],
                capture_output=True,
                text=True,
                timeout=2
            )

            if result.returncode == 0 and result.stdout.strip():
                if not raspberry_connected:
                    raspberry_connected = True
                    print("Raspberry Pi network is up")
                    update_status_display()
            else:
                if raspberry_connected:
                    raspberry_connected = False
                    print("Raspberry Pi network is down")
                    update_status_display()

        except Exception as e:
            print(f"Error checking RPi status: {e}")

        time.sleep(10)  # Check every 10 seconds

# ================= STARTUP SEQUENCE =================
def startup_sequence():
    """Initial startup actions"""
    print("Starting Smart Stand service...")
    time.sleep(2)  # wait for ESP to be ready

    send("CLEAR")
    time.sleep(0.2)
    send("0:Smart Stand")
    time.sleep(0.1)
    send("1:Initializing...")
    time.sleep(0.1)
    send("2:Raspberry Pi Ready")
    time.sleep(2)

    # Request WiFi status from ESP
    send("GET_WIFI_STATUS")

# ================= MAIN =================
if __name__ == "__main__":
    print("=" * 50)
    print("Smart Stand - Raspberry Pi Service")
    print("=" * 50)

    # Start serial reading thread
    serial_thread = threading.Thread(target=read_serial, daemon=True)
    serial_thread.start()
    print("Serial reader thread started")

    # Start Raspberry Pi status check thread
    status_thread = threading.Thread(target=check_raspberry_status, daemon=True)
    status_thread.start()
    print("Status checker thread started")

    # Run startup sequence
    startup_sequence()

    print("Service is running. Press Ctrl+C to exit.")
    print("Long press button for 5s to reboot Raspberry Pi")

    # Keep service alive
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("\nService stopped by user")
        send("CLEAR")
        send("4:Service Stopped")
