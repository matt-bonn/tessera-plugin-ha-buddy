# HA-Buddy for Tessera

An expressive animated companion face for your Tessera touch screens, visualizing your Home Assistant Voice Assist state and critical system health alerts.

## Set up

1. Install the **HA-Buddy** Home Assistant integration so `sensor.ha_buddy_assist_status`, `binary_sensor.ha_buddy_problem`, and `sensor.ha_buddy_problem_reason` are available.
2. Open **Tessera** in Home Assistant, go to **Plugins -> Add with a link**, and paste your repository URL.
3. Add **HA-Buddy** to your screen and wait for the firmware build to finish.
4. In **Layout**, place the **HA-Buddy Face** tile (or select **HA-Buddy Standby** under **Settings -> Screensaver**).
5. In the inspector, link your HA-Buddy sensors.

## Good to know

- Automatically adapts to your Tessera screen's light/dark theme and typography.
- Tap the face when everything is fine to pet HA-Buddy, or tap during an alert to open the detailed issue card.
