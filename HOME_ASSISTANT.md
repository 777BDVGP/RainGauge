# Help: link the Rain Gauge to Home Assistant

Home Assistant asks the gauge for its readings over your home WiFi (every 60
seconds) and records the history itself. Nothing to install on the gauge, no
MQTT broker, no cloud.

You will get:

| In Home Assistant | Entity ID | Meaning |
|---|---|---|
| Rain Gauge Outside Temperature | `sensor.rain_gauge_outside_temperature` | °C |
| Rain Gauge Inside Temperature | `sensor.rain_gauge_inside_temperature` | °C |
| Rain Gauge Rain Today | `sensor.rain_gauge_rain_today` | mm, starts again each day |
| Rain Gauge Rain This Month | `sensor.rain_gauge_rain_this_month` | mm, starts again each month |
| Rain Gauge Irrigate Today | `binary_sensor.rain_gauge_irrigate_today` | on = water today |

**You need:** gauge firmware **1.13.0** or later, and Home Assistant on the same
network as the gauge.

---

## Step 1 – Update the gauge and switch the link on

Open the gauge's **ABOUT** page. If the version is older than 1.13.0, press
**CHECK FOR UPDATE**, then **INSTALL FROM GITHUB**.

Then switch **SETTINGS → Home Assistant** to **ON** (it is off until you do).
The green bar at the top then shows **NORMAL | HA enabled**. While it is off,
`/api/sensors` and `/api/weather` answer "disabled" (error 404).

## Step 2 – Give the gauge a fixed IP address

Home Assistant must always find the gauge at the same address. Use **one** of
these:

- **In your router (easiest):** reserve an address for the gauge ("DHCP
  reservation" or "address binding").
- **On the gauge:** SETTINGS → **WiFi Networks** → pick your network, type its
  password, choose **Fixed IP**, enter a free address (for example
  `192.168.1.50`), press **ADD NETWORK**, then restart the gauge. Using the same
  network name replaces the old entry.

## Step 3 – Test the link

On a phone or PC, open (with your gauge's address):

```
http://192.168.1.50/api/sensors
```

You should see something like:

```json
{"temp_outside":21.3,"temp_inside":24.0,"rain_today":2.40,"rain_month":31.00,"irrigate":true,"sim":false,"version":"1.13.0"}
```

If you don't, fix this before going on (see *Troubleshooting*).

## Step 4 – Open Home Assistant's configuration file

Install the **File editor** add-on (newer versions call add-ons "apps"):
Settings → Add-ons → Add-on Store → **File editor** → Install → Start → Open web
UI. Open `configuration.yaml` (folder icon, top left).

If you already edit this file another way (Studio Code Server, Samba), use that.

## Step 5 – Add the gauge

Paste this at the **end** of `configuration.yaml` and replace `192.168.1.50`
with your gauge's address. Keep the spaces at the start of each line exactly as
shown, and use no tabs.

```yaml
rest:
  - resource: http://192.168.1.50/api/sensors
    scan_interval: 60
    sensor:
      - name: "Rain Gauge Outside Temperature"
        unique_id: raingauge_temp_outside
        value_template: "{{ value_json.temp_outside }}"
        availability: "{{ value_json.temp_outside is not none }}"
        device_class: temperature
        unit_of_measurement: "°C"
        state_class: measurement
      - name: "Rain Gauge Inside Temperature"
        unique_id: raingauge_temp_inside
        value_template: "{{ value_json.temp_inside }}"
        availability: "{{ value_json.temp_inside is not none }}"
        device_class: temperature
        unit_of_measurement: "°C"
        state_class: measurement
      - name: "Rain Gauge Rain Today"
        unique_id: raingauge_rain_today
        value_template: "{{ value_json.rain_today }}"
        availability: "{{ value_json.rain_today is not none }}"
        device_class: precipitation
        unit_of_measurement: "mm"
        state_class: total_increasing
      - name: "Rain Gauge Rain This Month"
        unique_id: raingauge_rain_month
        value_template: "{{ value_json.rain_month }}"
        availability: "{{ value_json.rain_month is not none }}"
        device_class: precipitation
        unit_of_measurement: "mm"
        state_class: total_increasing
    binary_sensor:
      - name: "Rain Gauge Irrigate Today"
        unique_id: raingauge_irrigate
        value_template: "{{ value_json.irrigate }}"
        availability: "{{ value_json.irrigate is not none }}"
```

- **Already have a `rest:` line?** Don't add a second one. Paste everything
  *below* `rest:` under your existing one.
- **No inside sensor?** Delete the *Inside Temperature* block (7 lines).

Save the file.

## Step 6 – Check and restart

1. Developer tools → **YAML** → **Check configuration**. (Developer tools is in
   the sidebar or under Settings, depending on your version.) Fix any error it
   reports.
2. Press **Restart** → *Restart Home Assistant*.
3. After a minute, open Settings → Devices & services → **Entities** and search
   for **rain gauge**.

## Step 7 – Show it on your dashboard

Open your dashboard → pencil (**Edit**) → **Add card** → **Manual**, paste, save.

Current readings:

```yaml
type: entities
title: Rain Gauge
entities:
  - sensor.rain_gauge_outside_temperature
  - sensor.rain_gauge_inside_temperature
  - sensor.rain_gauge_rain_today
  - sensor.rain_gauge_rain_this_month
  - binary_sensor.rain_gauge_irrigate_today
```

Daily rainfall bars (needs a few hours of data first):

```yaml
type: statistics-graph
title: Daily rainfall
chart_type: bar
period: day
days_to_show: 30
stat_types:
  - change
entities:
  - sensor.rain_gauge_rain_today
```

Temperature history:

```yaml
type: history-graph
title: Temperatures
hours_to_show: 48
entities:
  - sensor.rain_gauge_outside_temperature
  - sensor.rain_gauge_inside_temperature
```

### How long is it kept?

Home Assistant keeps detailed history for 10 days by default. Hourly statistics
of the temperature and rain sensors are kept long term; the *Irrigate Today*
on/off history is not.

## Alternative: /api/weather

The gauge also answers `http://<gauge ip>/api/weather`:

```json
{"temp_c":29.8,"temp_min_c":18.2,"temp_max_c":31.4,"rain_today_mm":0.00,"rain_month_mm":50.00,"rain_last_tip":"2026-11-29 17:42","tips_since_boot":0,"bucket_open":true,"uptime_s":123456,"time":"2026-11-30 11:01"}
```

For just outside temperature, rain today and rain this month, polled every 5
minutes, use this **instead of** Step 5 (replace the address). Using both records
the same readings twice.

```yaml
rest:
  - resource: http://192.168.1.50/api/weather
    scan_interval: 300
    sensor:
      - name: "Rain Gauge Outside Temperature"
        unique_id: raingauge_temp_outside
        value_template: "{{ value_json.temp_c }}"
        availability: "{{ value_json.temp_c is not none }}"
        device_class: temperature
        unit_of_measurement: "°C"
        state_class: measurement
      - name: "Rain Gauge Rain Today"
        unique_id: raingauge_rain_today
        value_template: "{{ value_json.rain_today_mm }}"
        availability: "{{ value_json.rain_today_mm is not none }}"
        device_class: precipitation
        unit_of_measurement: "mm"
        state_class: total_increasing
      - name: "Rain Gauge Rain This Month"
        unique_id: raingauge_rain_month
        value_template: "{{ value_json.rain_month_mm }}"
        availability: "{{ value_json.rain_month_mm is not none }}"
        device_class: precipitation
        unit_of_measurement: "mm"
        state_class: total_increasing
```

Overview graphs (temperature as a line, rain as bars):

```yaml
type: history-graph
title: Outside temperature
hours_to_show: 48
entities:
  - sensor.rain_gauge_outside_temperature
```

```yaml
type: statistics-graph
title: Daily rainfall
chart_type: bar
period: day
days_to_show: 30
stat_types:
  - change
entities:
  - sensor.rain_gauge_rain_today
```

---

## Optional – water only when the gauge says so

Settings → Automations & scenes → Create automation → three dots → **Edit in
YAML**. Replace `switch.garden_valve` with your own valve or relay, and set your
time and duration.

```yaml
alias: Water garden when the rain gauge says so
triggers:
  - trigger: time
    at: "06:00:00"
conditions:
  - condition: state
    entity_id: binary_sensor.rain_gauge_irrigate_today
    state: "on"
actions:
  - action: switch.turn_on
    target:
      entity_id: switch.garden_valve
  - delay:
      minutes: 15
  - action: switch.turn_off
    target:
      entity_id: switch.garden_valve
```

If the gauge is offline or unsure, the sensor is not `on` and nothing is
watered. If Home Assistant restarts during the 15 minutes, the valve is **not**
switched off by this automation, so use a valve with its own maximum run time.

---

## Troubleshooting

| Problem | What to do |
|---|---|
| `/api/sensors` does not open | Check the address, that the phone/PC is on the same network, and that the gauge pages open at all. |
| `/api/sensors` says "disabled" (404) | Switch **SETTINGS → Home Assistant** ON (Step 1). |
| `/api/sensors` says "Not found", shows error 500 or is blank | The gauge still has old firmware: Step 1. |
| `/api/sensors` asks for a login | You are outside your home network. Home Assistant must be on the same network as the gauge. |
| Browser works, Home Assistant shows nothing | Check the address in `resource:`. Use the number, not `raingauge.local`. Look in Settings → System → **Logs** for "rest". Guest or IoT WiFi networks may block the connection. |
| Configuration check fails | Usually spacing, or a second `rest:` line. |
| All entities *unavailable* | Gauge off or its address changed (Step 2). Or **Simulation Mode** is on. |
| Temperature *unavailable* | That temperature sensor is not connected. |
| Rain *unavailable* | The gauge's clock is not set yet (it needs the internet time after start-up). |
| *Irrigate Today* *unavailable* | Irrigation method is *No Irrigation*, or the clock is not set yet. |
| After a factory reset | WiFi and a fixed IP set on the gauge are erased: set them again (Step 2). |

## Good to know

- Values are always sent in °C and mm; Home Assistant can show other units
  (entity → gear icon → unit).
- `null` in `/api/sensors` means unknown. In **Simulation Mode** every reading is
  `null`, so made-up data never enters your history.
- Rain is counted in 30-second windows. A restart loses tips that are not yet
  saved, so **Rain Today** can drop slightly; Home Assistant may then treat it as
  a reset and count some rain twice in its long-term totals. The gauge's own
  REPORTS page is the reference.
- On your home network `/api/sensors` needs no password, like the gauge's
  other pages. From outside (a port forward) it needs the remote access login,
  so Home Assistant must be on your home network.

## Remove it again

Delete the block you added in Step 5, restart Home Assistant, and delete any
cards or automations that used it.

---

*Home Assistant link and this guide contributed in firmware 1.13.0.*
