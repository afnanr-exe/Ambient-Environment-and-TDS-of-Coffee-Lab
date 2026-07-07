# ASTAR Coffee Experiment
### "I Spent $200 To Prove My Kitchen Is Ruining My Coffee"

> *Pretentiously technical. Genuinely accessible. Overengineered solutions to problems you didn't know you had.*

A controlled science experiment testing whether ambient temperature and humidity affect coffee TDS (Total Dissolved Solids) and extraction yield — using a Keurig as a deliberately controlled brewing variable, an ESP32 sensor node, and a full IoT data pipeline.

**YouTube:** [@ASTAR_afnan](https://youtube.com/@ASTAR_afnan)

---

## The Hypothesis

The UC Davis Coffee Center (Batali et al., 2020) found that TDS and extraction yield predict coffee taste better than brew temperature alone. But what about the *ambient* environment? If your room is cold, humid, or dry — does that change what ends up in your cup?

**Short answer: yes.**

---

## Results

| Room | Avg Temp | Avg Humidity | Avg TDS | Avg Yield |
|------|----------|-------------|---------|-----------|
| sistersroom (humid) | 28.0°C | 93.1% | 2.635% | 39.36% |
| afnanroom (baseline) | 28.6°C | 57.6% | 2.571% | 35.06% |
| ACroom (cool/dry) | 25.9°C | 62.3% | 2.019% | 27.27% |

**Pearson correlation (vs TDS):**
- Temperature: r = 0.6941 (strong)
- Humidity: r = 0.3975 (moderate)

The AC room produced measurably weaker coffee than the humid room — a 0.6% TDS difference, which is 12x the human detection threshold identified in the UC Davis study.

---

## Hardware

| Component | Purpose |
|-----------|---------|
| ESP32 DevKit 38-pin | WiFi microcontroller |
| DHT22 sensor module (3-pin) | Ambient temp + humidity |
| I2C OLED 0.96" (SSD1306) | Live readings display |
| LAFmate BM101 refractometer | Brix → TDS measurement |
| BAGAIL BASICS scale (0.1g) | Output weight measurement |
| Keurig with reusable metal pods | Controlled brew variable |

---

## Wiring

### DHT22 (3-pin module — no external resistor needed)
| DHT22 Pin | ESP32 Pin |
|-----------|-----------|
| + (VCC) | 3V3 |
| out (DATA) | D4 |
| - (GND) | GND |

### OLED (I2C)
| OLED Pin | ESP32 Pin |
|----------|-----------|
| VCC | 3V3 |
| GND | GND |
| SCL | D22 |
| SDA | D21 |

---

## Software Stack

```
DHT22 sensor
    ↓  (press Enter after each brew)
ESP32 — Arduino C++
    ↓  (WiFi HTTP POST, JSON payload)
Python Flask server — server.py
    ↓  (SQLite insert)
coffee.db
    ↓  (manual TDS + weight entry)
python update.py <brew_id>
    ↓  (extraction yield calculated)
DB Browser for SQLite — SQL analysis
```

---

## Setup

### Arduino Libraries (install via Library Manager)
- DHT sensor library — Adafruit
- Adafruit Unified Sensor — Adafruit
- Adafruit SSD1306 — Adafruit
- Adafruit GFX Library — Adafruit
- ArduinoJson — Benoit Blanchon (v6.x)

### Python Dependencies
```bash
pip install flask requests
```

### Configure the sketch
Open `astar_esp32_READY.ino` and edit these four lines:
```cpp
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_IP     = "YOUR_LAPTOP_IP";  // run ipconfig / ifconfig
const char* ROOM_LABEL    = "warm_kitchen";    // change per session
```

---

## Running the Experiment

**Terminal 1 — start Flask server:**
```bash
python server.py
```

**Arduino IDE — flash ESP32, open Serial Monitor at 115200 baud**

**After each brew:**
1. Press Enter in Serial Monitor
2. Read Brix on refractometer → multiply by 0.85 → TDS%
3. Weigh liquid output on scale
4. In Terminal 2:
```bash
python update.py <brew_id>
```

**View live dashboard:**
```
http://localhost:5000
```

**Reset database between sessions:**
```bash
python reset_db.py
```

---

## SQL Analysis Queries

```sql
-- Average TDS by room
SELECT room_label, COUNT(*) as brews,
ROUND(AVG(temperature_c),1) as avg_temp,
ROUND(AVG(humidity_pct),1) as avg_humidity,
ROUND(AVG(tds_pct),3) as avg_tds,
ROUND(AVG(extraction_yield),2) as avg_yield
FROM brews WHERE tds_pct IS NOT NULL
GROUP BY room_label ORDER BY avg_tds DESC;

-- Pearson r: humidity vs TDS
SELECT ROUND(
    (COUNT(*) * SUM(humidity_pct * tds_pct) - SUM(humidity_pct) * SUM(tds_pct)) /
    SQRT(
        (COUNT(*) * SUM(humidity_pct*humidity_pct) - SUM(humidity_pct)*SUM(humidity_pct)) *
        (COUNT(*) * SUM(tds_pct*tds_pct) - SUM(tds_pct)*SUM(tds_pct))
    ), 4) AS pearson_r_humidity_vs_tds
FROM brews WHERE tds_pct IS NOT NULL;

-- Pearson r: temperature vs TDS
SELECT ROUND(
    (COUNT(*) * SUM(temperature_c * tds_pct) - SUM(temperature_c) * SUM(tds_pct)) /
    SQRT(
        (COUNT(*) * SUM(temperature_c*temperature_c) - SUM(temperature_c)*SUM(temperature_c)) *
        (COUNT(*) * SUM(tds_pct*tds_pct) - SUM(tds_pct)*SUM(tds_pct))
    ), 4) AS pearson_r_temp_vs_tds
FROM brews WHERE tds_pct IS NOT NULL;
```

---

## Scientific Basis

**Primary source:**
Batali, M.E., Cotter, A.R., Ristenpart, W.D., Guinard, J.X. (2020). *Brew temperature, at fixed brew strength and extraction, has little impact on the sensory profile of drip brew coffee.* Scientific Reports.
[Full text — PMC7536440](https://pmc.ncbi.nlm.nih.gov/articles/PMC7536440/)

**Key finding:** TDS and extraction yield predict taste. Temperature is a proxy — it matters only because it affects TDS. Ambient environment shifts TDS independently of the machine.

---

## Resume Lines

- Designed end-to-end IoT data pipeline: DHT22 → ESP32 (WiFi HTTP POST) → Python Flask REST API → SQLite database with live web dashboard
- Programmed ESP32 in C++ using Arduino framework; implemented DHT22 sensor integration, JSON serialization (ArduinoJson), and HTTP client communication (HTTPClient)
- Built REST API in Python (Flask) with SQLite persistence; GET/POST routes for sensor ingestion and manual data entry
- Conducted controlled scientific experiment applying TDS and extraction yield methodology (UC Davis/SCA standards)
- Authored SQL analytical queries including Pearson correlation coefficient, SCA Golden Cup classification, and within-group variance analysis

---

*ASTAR — Video 1 of 3*
