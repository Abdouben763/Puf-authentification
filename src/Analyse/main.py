from database.database import Database
from serial_comm.serial_connection import Serial_connection
from processing.mask import PufAnalyzer

db_path = "./database/puf_Matheodata.db"
s = Serial_connection()

s.read_data(db_path)
