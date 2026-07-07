-- ══════════════════════════════════════════
-- ASTAR Coffee Experiment — SQL Analysis
-- Run in DB Browser for SQLite
-- coffee.db → Execute SQL tab
-- Outliers excluded: brews #4 and #15
-- ══════════════════════════════════════════


-- ── QUERY 1: Average TDS by room ──────────
-- Your main result
SELECT
    room_label,
    COUNT(*) as brews,
    ROUND(AVG(temperature_c),1) as avg_temp,
    ROUND(AVG(humidity_pct),1) as avg_humidity,
    ROUND(AVG(tds_pct),3) as avg_tds,
    ROUND(AVG(extraction_yield),2) as avg_yield
FROM brews
WHERE tds_pct IS NOT NULL
AND id NOT IN (4, 15)
GROUP BY room_label
ORDER BY avg_tds DESC;


-- ── QUERY 2: Pearson r — Humidity vs TDS ──
-- How strongly does humidity predict TDS?
-- Range: -1 to +1. Above 0.5 = meaningful.
SELECT ROUND(
    (COUNT(*) * SUM(humidity_pct * tds_pct) - SUM(humidity_pct) * SUM(tds_pct)) /
    SQRT(
        (COUNT(*) * SUM(humidity_pct*humidity_pct) - SUM(humidity_pct)*SUM(humidity_pct)) *
        (COUNT(*) * SUM(tds_pct*tds_pct) - SUM(tds_pct)*SUM(tds_pct))
    ), 4) AS pearson_r_humidity_vs_tds
FROM brews
WHERE tds_pct IS NOT NULL
AND id NOT IN (4, 15);


-- ── QUERY 3: Pearson r — Temperature vs TDS
-- How strongly does temperature predict TDS?
SELECT ROUND(
    (COUNT(*) * SUM(temperature_c * tds_pct) - SUM(temperature_c) * SUM(tds_pct)) /
    SQRT(
        (COUNT(*) * SUM(temperature_c*temperature_c) - SUM(temperature_c)*SUM(temperature_c)) *
        (COUNT(*) * SUM(tds_pct*tds_pct) - SUM(tds_pct)*SUM(tds_pct))
    ), 4) AS pearson_r_temp_vs_tds
FROM brews
WHERE tds_pct IS NOT NULL
AND id NOT IN (4, 15);


-- ── QUERY 4: Every brew with SCA verdict ──
SELECT
    id,
    room_label,
    temperature_c,
    humidity_pct,
    tds_pct,
    ROUND(extraction_yield,2) as yield_pct,
    CASE
        WHEN tds_pct BETWEEN 1.15 AND 1.35
         AND extraction_yield BETWEEN 18 AND 22 THEN 'GOLDEN CUP'
        WHEN extraction_yield < 18              THEN 'Underextracted'
        WHEN extraction_yield > 22              THEN 'Overextracted'
        WHEN tds_pct < 1.15                     THEN 'Too weak'
        WHEN tds_pct > 1.35                     THEN 'Too strong'
        ELSE 'Measured'
    END as verdict
FROM brews
WHERE tds_pct IS NOT NULL
ORDER BY id;


-- ── QUERY 5: Full summary — one row ───────
SELECT
    COUNT(*)                              AS total_brews,
    COUNT(DISTINCT room_label)            AS rooms_tested,
    ROUND(MIN(tds_pct), 3)              AS min_tds,
    ROUND(MAX(tds_pct), 3)              AS max_tds,
    ROUND(MAX(tds_pct)-MIN(tds_pct), 3) AS tds_spread,
    ROUND(AVG(tds_pct), 3)             AS mean_tds,
    ROUND(MIN(extraction_yield), 2)      AS min_yield,
    ROUND(MAX(extraction_yield), 2)      AS max_yield,
    ROUND(AVG(extraction_yield), 2)      AS mean_yield
FROM brews
WHERE tds_pct IS NOT NULL
AND id NOT IN (4, 15);


-- ── QUERY 6: Within-room variance ─────────
-- High range in same room = Keurig inconsistency
SELECT
    room_label,
    COUNT(*)                                  AS n,
    ROUND(AVG(tds_pct), 3)                  AS mean_tds,
    ROUND(MAX(tds_pct) - MIN(tds_pct), 3)   AS tds_range,
    ROUND(AVG(extraction_yield), 2)           AS mean_yield
FROM brews
WHERE tds_pct IS NOT NULL
AND id NOT IN (4, 15)
GROUP BY room_label
ORDER BY tds_range DESC;
