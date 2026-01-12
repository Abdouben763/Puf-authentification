from collections import defaultdict
import sqlite3


class Database:
    def __init__(self, db_path):
        self.db_path = db_path
        self.conn = None

    def connect(self):
        self.conn = sqlite3.connect(self.db_path)
        self.cursor = self.conn.cursor()

    def create_tables(self):
        self.connect()
        self.cursor.execute(
            """ 
            CREATE TABLE IF NOT EXISTS tests (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            description TEXT)
            """
        )

        self.cursor.execute(
            """
            CREATE TABLE IF NOT EXISTS sram_data (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            test_id INTEGER,
            address INTEGER,
            bitstring TEXT,
            FOREIGN KEY(test_id) REFERENCES tests(id))
            """
        )

    def insert_test(self):

        self.cursor.execute(
            "INSERT INTO tests (description) VALUES (?)", ("Dump UART",)
        )
        self.conn.commit()
        return self.cursor.lastrowid

    def insert_sram_data(self, test_id, addr, bitstring):
        self.cursor.execute(
            "INSERT INTO sram_data (test_id, address, bitstring) VALUES (?, ?, ?)",
            (test_id, addr, bitstring),
        )
        self.conn.commit()
        
    def load_data_string(self):
        self.connect()
        self.cursor.execute(
            "SELECT test_id, address, bitstring from sram_data "
            "ORDER BY test_id, address"
        )
        data_by_test = defaultdict(list)
        for test_id, address, bitstring in self.cursor.fetchall():
            data_by_test[test_id].append(bitstring)
        test_data = {
            test_id: "".join(words) for test_id, words in data_by_test.items()
        }
        self.close()
        return test_data

    def close(self):
        if self.conn:
            self.conn.close()
