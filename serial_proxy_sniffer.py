import serial
import threading
import sys
import time

def read_and_forward(port_in, port_out, label):
    while True:
        try:
            data = port_in.read(port_in.in_waiting or 1)
            if data:
                hex_data = ' '.join([f'{b:02X}' for b in data])
                print(f"[{label}] {hex_data}")
                port_out.write(data)
        except Exception as e:
            print(f"Error reading/writing {label}: {e}")
            break

def main():
    if len(sys.argv) != 3:
        print("Usage: python serial_proxy_sniffer.py <Virtual_COM_Port> <Physical_COM_Port>")
        print("Example: python serial_proxy_sniffer.py COM2 COM3")
        print("Make HDS connect to COM2. COM3 connects to the actual HIM.")
        sys.exit(1)

    v_port = sys.argv[1]
    p_port = sys.argv[2]

    try:
        # Note: Depending on OS/setup, creating the virtual port might require com0com (Windows) or socat (Linux)
        # This assumes the ports are already created/available.
        print(f"Opening Virtual Port {v_port} for HDS software...")
        hds_serial = serial.Serial(v_port, 115200, timeout=0.1)

        print(f"Opening Physical Port {p_port} for HIM hardware...")
        him_serial = serial.Serial(p_port, 115200, timeout=0.1)

        print("--- Sniffer Active ---")

        t1 = threading.Thread(target=read_and_forward, args=(hds_serial, him_serial, "HDS -> HIM"))
        t2 = threading.Thread(target=read_and_forward, args=(him_serial, hds_serial, "HIM -> HDS"))

        t1.daemon = True
        t2.daemon = True

        t1.start()
        t2.start()

        while True:
            time.sleep(1)

    except Exception as e:
        print(f"Setup Error: {e}")

if __name__ == "__main__":
    main()
