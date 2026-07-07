import sqlite3

conn = sqlite3.connect("coffee.db")
conn.execute("DELETE FROM brews")
conn.execute("DELETE FROM sqlite_sequence WHERE name='brews'")
conn.commit()
conn.close()
print("Database cleared. Ready for real brews.")