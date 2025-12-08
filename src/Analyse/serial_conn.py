import serial
import serial.tools.list_ports
import database
from database.database import Database
import time


class Serial_connection:
    def __init__(self) -> None:
        self.devices = [(0x0483, 0x374B)]  # add devices here
        self.port = None

    def detect_port(self):
        for p in serial.tools.list_ports.comports():
            for vid, pid in self.devices:
                if p.vid == vid and p.pid == pid:
                    self.port = p.device
                    return self.port

        return None

    def connect(self, baudrate=115200):
        if not self.port:
            self.detect_port()
        if not self.port:
            print("No device")
            return None

        return serial.Serial(self.port, baudrate=baudrate)

    def read_data(self, db_path):
        db = Database(db_path)
        db.connect()
        print("Waiting for connection")
        while not self.port:
            s = self.connect()
            print("still watiting")
            time.sleep(1)
        print("Device connected")
        print("READING UART")
        test_id = db.insert_test()
        print(f"test ID created : {test_id}")
        while True:
            line = s.readline().decode(errors="ignore").strip()
            if not line:
                continue

            if line.startswith("SRAM["):
                try:
                    parts = line.split("=")
                    address = int(parts[0].split("[]")[1].split("]")[0])
                    bitstring = parts[1].split()
                    db.insert_sram_data(test_id, address, bitstring)

                except Exception as e:
                    print(f"error on line {line} : {e} ")
            elif line.startswith("SRAM Dump Complete"):
                print("End of reading")
                break
