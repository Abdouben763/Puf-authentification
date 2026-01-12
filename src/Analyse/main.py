from Database_manager import Database
from Puf_analyzer import PufAnalyzer
from Serial_Connection import Serial_connection
from Pre_Processing import DataPreProcessor
import os

base_dir = os.path.dirname(os.path.abspath(__file__))

db_path_stm32f103 = os.path.join(base_dir, "data", "puf_Matheodata.db")
db_path_stm32l152 = os.path.join(base_dir, "data", "puf_data.db")


db = Database(db_path_stm32f103)

data = db.load_data_string()

pre = DataPreProcessor(data)
mask = pre.build_mask()
unstable_bits = pre.get_unstable_bits()

print(len(unstable_bits))

# puf_anlayse = PufAnalyzer(data)
#
# mask = puf_anlayse.define_mask()
