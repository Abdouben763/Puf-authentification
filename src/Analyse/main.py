from database import Database
from pre_processing import PufAnalyzer
from serial_conn import Serial_connection
import os

base_dir = os.path.dirname(os.path.abspath(__file__))

db_path_stm32f103 = os.path.join(base_dir, "data", "puf_Matheodata.db")
db_path_stm32l152 = os.path.join(base_dir, "data", "puf_data.db")


db = Database(db_path_stm32f103)


data = db.load_data_string()

puf_anlayse = PufAnalyzer(data)

mask = puf_anlayse.define_mask()
