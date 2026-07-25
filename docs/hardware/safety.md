# Safety

This project includes low-voltage electronics and a mains-powered 12 V power supply. Treat the mains side as dangerous.

## Mains Voltage

230 V AC can cause serious injury or death. Work on the mains side must only be performed by qualified people with the necessary knowledge and tools.

Minimum requirements:

- Proper strain relief for mains cable entry.
- Enclosed and touch-safe mains terminals.
- Correct fuse selection.
- Mechanical separation between mains and low-voltage wiring.
- No exposed live conductors.
- Protective earth where required by the power supply and enclosure design.

## Separation

Keep these areas physically separated inside the climate control box:

- AC input and PSU primary side.
- DC 12 V distribution.
- Logic-level wiring and ESP32 boards.

Do not route low-voltage signal wires over exposed mains terminals.

## Fusing

The exact fuse rating depends on the selected power supply. The design target discussed for the current build is a slow-blow primary fuse around T800 mA for a 12 V / 5 A PSU. Verify this against the actual PSU datasheet.

Optional secondary fuses:

- 12 V fan rail: about 2–2.5 A, depending on fan current.
- Logic rail: about 1 A.

## Fire and Thermal Considerations

- Use a reputable enclosed power supply.
- Do not overload the buck converter.
- Provide airflow for the control box itself.
- Mount the DS18B20 box sensor near heat-producing components.
- Ensure cables cannot rub against fan blades or sharp sheet-metal edges.

## Firmware Safety Boundary

ESP2 must remain the only safety-relevant controller. ESP1 is only an HMI. Loss of the display must not stop fan control or alarm handling.
