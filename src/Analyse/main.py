from Database_manager import Database
from Puf_analyzer import PufAnalyzer
from Serial_Connection import Serial_connection
from Pre_Processing import DataPreProcessor
import os

base_dir = os.path.dirname(os.path.abspath(__file__))

db_path_stm32f103 = os.path.join(base_dir, "data", "puf_Matheodata.db")
db_path_stm32l152 = os.path.join(base_dir, "data", "puf_data.db")

db = Database(db_path_stm32f103)

# Collect data from serial connection and store it in the database
# serial_conn = Serial_connection()
# serial_conn.connect()
# serial_conn.read_data(db_path_stm32f103)
# serial_conn.disconnect()

# Load data from the database
db.connect()
data = db.load_data_string()

print(f"Data's length: {len(data) if data else 0}")
#print(f"Données {data}")

#Perform mask & PUF analysis
pre = DataPreProcessor(data)
mask = pre.build_mask()
unstable_bits = pre.get_unstable_bits()
print(f"Unstable bits: {len(unstable_bits)}")

# puf_anlayse = PufAnalyzer(data)
#
# mask = puf_anlayse.define_mask()
