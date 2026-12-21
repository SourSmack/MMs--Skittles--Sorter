# 3D-printed parts

<img src="../docs/images/exploded.webp" width="100%" alt="Exploded view of the sorter in three stacks: the enclosure, the sorting head, and the carousel with the base. Each part has a number.">

All parts of the sorter are here. The numbers in the picture match the tables below. The orange parts turn with a motor, and the cups with them.

**A** is a stepper motor, **B** a clamp coupler, **C** the breadboard with the ESP32 and the drivers.

> [!TIP]
> Click a part in the tables to turn it around in GitHub's 3D viewer. [`Assembled_view_only.stl`](Assembled_view_only.stl) shows the whole machine with the shells cut open. It is only for looking, don't print it.

- [What to print](#what-to-print)
- [Print settings](#print-settings)
- [Parts](#parts)
- [Measure before you print](#measure-before-you-print)
- [Hardware](#hardware)
- [Assembly](#assembly)

## What to print

Print folders 1, 4 and 5, and **one** of the two adapters:

| Adapter | Folder | For |
|:-:|---|---|
| **A** | `2_Adapter_A_camera` | A webcam and an LED disc. The firmware uses this one. |
| **B** | `3_Adapter_B_color_sensor` | A TCS34725 colour sensor (21 × 21 mm board). The firmware has no driver for it yet. |

All files together, with both adapters, take about **84 hours** and **1.3 kg** of filament.

Print in this order, so you find a bad fit early:

1. `Coupler_cap` (about 1 hour). Check that it fits onto the clamp coupler and the motor shaft. This is the tightest fit in the whole build.
2. `Main_holder` and your adapter. Check that the adapter slides in and clicks.
3. The rest of the mechanism.
4. The enclosure last, once the mechanism works.

<details>
<summary><b>I already have an older version of this machine</b></summary>

- The parts in `5_Old_parts_unchanged` did not change. You can reuse yours.
- The old funnel can stay if it does not rub on `Main_holder`.
- `Base_plate` must be the new one. It has a recess for the 36.6 mm motor.

</details>

## Print settings

| Setting | Value |
|---|---|
| Nozzle | 0.4 mm |
| Layer height | 0.2 mm |
| Perimeters | 3 |
| Infill | 15 %, gyroid |
| Wall generator | Arachne. The coupler stubs have walls of only 0.75 mm. |
| Material | PLA. PETG is better for `Lower_motor_mount` and `Upper_motor_plate`, because the motors get warm. |
| Bed | at least 220 × 220 mm |

Every file already lies the way it should be printed. You may only turn it around the vertical axis.

The end of a file name tells you the rest:

| Ending | Meaning |
|---|---|
| `_x6` | print six copies |
| `_SUPPORTS` | turn supports on |
| `_BRIM` | turn a brim on: 5 mm, or 8 mm for `Cup_door` |

Only three files need supports:

- **`Main_holder`**: supports everywhere. They sit in the disc slot and in the adapter bay, and you pull them out through the open side.
- **`Adapter_A_body`**: supports from the build plate only.
- **`Funnel`**: supports from the build plate only. They are needed only under the arch next to the holder. If the slicer also fills the three post sockets, block it there.

In PrusaSlicer, untick *Don't support bridges* for `Main_holder` and `Adapter_A_body`. Otherwise the largest ceilings stay unsupported.

## Parts

Times and weights are PrusaSlicer estimates for all copies of a part.

### Mechanism

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 1 | <a href="1_Mechanism/Base_plate_x1.stl"><img src="images/Base_plate.webp" width="110" alt="Base plate"></a> | [Base plate](1_Mechanism/Base_plate_x1.stl) | 1 | – | 5h 21m | 96.6 g | 189 × 189 × 7 |
| 2 | <a href="1_Mechanism/Post_A_x1_BRIM.stl"><img src="images/Post_A.webp" width="110" alt="Post A"></a> | [Post A](1_Mechanism/Post_A_x1_BRIM.stl) | 1 | brim 5 mm | 1h 44m | 19.1 g | 25 × 29 × 166 |
| 3 | <a href="1_Mechanism/Post_B_x1_BRIM.stl"><img src="images/Post_B.webp" width="110" alt="Post B"></a> | [Post B](1_Mechanism/Post_B_x1_BRIM.stl) | 1 | brim 5 mm | 1h 44m | 19.1 g | 25 × 29 × 166 |
| 4 | <a href="1_Mechanism/Post_C_cable_holes_x1_BRIM.stl"><img src="images/Post_C_cable_holes.webp" width="110" alt="Post C cable holes"></a> | [Post C cable holes](1_Mechanism/Post_C_cable_holes_x1_BRIM.stl) | 1 | brim 5 mm | 2h 26m | 22.8 g | 29 × 25 × 166 |
| 5 | <a href="1_Mechanism/Lower_motor_mount_x1.stl"><img src="images/Lower_motor_mount.webp" width="110" alt="Lower motor mount"></a> | [Lower motor mount](1_Mechanism/Lower_motor_mount_x1.stl) | 1 | – | 1h 40m | 24.9 g | 92 × 91 × 28 |
| 6 | <a href="1_Mechanism/Coupler_cap_x1.stl"><img src="images/Coupler_cap.webp" width="110" alt="Coupler cap"></a> | [Coupler cap](1_Mechanism/Coupler_cap_x1.stl) | 1 | – | 56m | 7.5 g | 31 × 31 × 29 |
| 7 | <a href="1_Mechanism/Carousel_plate_x1.stl"><img src="images/Carousel_plate.webp" width="110" alt="Carousel plate"></a> | [Carousel plate](1_Mechanism/Carousel_plate_x1.stl) | 1 | – | 2h 29m | 43.7 g | 134 × 134 × 7 |
| 8 | <a href="1_Mechanism/Sensor_flag_x1.stl"><img src="images/Sensor_flag.webp" width="110" alt="Sensor flag"></a> | [Sensor flag](1_Mechanism/Sensor_flag_x1.stl) | 1 | – | 3m | 0.2 g | 10 × 5 × 12 |
| 9 | <a href="1_Mechanism/Cup_x6.stl"><img src="images/Cup.webp" width="110" alt="Cup"></a> | [Cup](1_Mechanism/Cup_x6.stl) | 6 | – | 4h 06m | 65.8 g | 46 × 46 × 40 |
| 10 | <a href="1_Mechanism/Outlet_chute_x1_BRIM.stl"><img src="images/Outlet_chute.webp" width="110" alt="Outlet chute"></a> | [Outlet chute](1_Mechanism/Outlet_chute_x1_BRIM.stl) | 1 | brim 5 mm | 30m | 5.7 g | 28 × 47 × 21 |
| 11 | <a href="1_Mechanism/Main_holder_x1_SUPPORTS.stl"><img src="images/Main_holder.webp" width="110" alt="Main holder"></a> | [Main holder](1_Mechanism/Main_holder_x1_SUPPORTS.stl) | 1 | supports | 2h 50m | 41.7 g | 165 × 154 × 47 |
| 12 | <a href="1_Mechanism/Lower_disc_x1.stl"><img src="images/Lower_disc.webp" width="110" alt="Lower disc"></a> | [Lower disc](1_Mechanism/Lower_disc_x1.stl) | 1 | – | 1h 35m | 25.3 g | 140 × 140 × 3 |
| 13 | <a href="1_Mechanism/Upper_disc_x1.stl"><img src="images/Upper_disc.webp" width="110" alt="Upper disc"></a> | [Upper disc](1_Mechanism/Upper_disc_x1.stl) | 1 | – | 3h 53m | 61 g | 139 × 139 × 16 |
| 14 | <a href="1_Mechanism/Ring_x1.stl"><img src="images/Ring.webp" width="110" alt="Ring"></a> | [Ring](1_Mechanism/Ring_x1.stl) | 1 | – | 1h 13m | 19.6 g | 149 × 148 × 7 |
| 15 | <a href="1_Mechanism/Funnel_x1_SUPPORTS.stl"><img src="images/Funnel.webp" width="110" alt="Funnel"></a> | [Funnel](1_Mechanism/Funnel_x1_SUPPORTS.stl) | 1 | supports | 8h 44m | 150.7 g | 189 × 189 × 70 |

### Adapter A: camera

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 16 | <a href="2_Adapter_A_camera/Adapter_A_body_x1_SUPPORTS.stl"><img src="images/Adapter_A_body.webp" width="110" alt="Adapter A body"></a> | [Adapter A body](2_Adapter_A_camera/Adapter_A_body_x1_SUPPORTS.stl) | 1 | supports | 1h 45m | 22.8 g | 49 × 41 × 41 |
| 17 | <a href="2_Adapter_A_camera/LED_cover_x1.stl"><img src="images/LED_cover.webp" width="110" alt="LED cover"></a> | [LED cover](2_Adapter_A_camera/LED_cover_x1.stl) | 1 | – | 5m | 1.1 g | 25 × 26 × 3 |

### Adapter B: colour sensor

Print these only if you use the colour sensor instead of the camera. They are not in the picture.

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| – | <a href="3_Adapter_B_color_sensor/Adapter_B_body_x1.stl"><img src="images/Adapter_B_body.webp" width="110" alt="Adapter B body"></a> | [Adapter B body](3_Adapter_B_color_sensor/Adapter_B_body_x1.stl) | 1 | – | 1h 06m | 12.4 g | 38 × 41 × 27 |
| – | <a href="3_Adapter_B_color_sensor/Adapter_B_lid_x1.stl"><img src="images/Adapter_B_lid.webp" width="110" alt="Adapter B lid"></a> | [Adapter B lid](3_Adapter_B_color_sensor/Adapter_B_lid_x1.stl) | 1 | – | 7m | 1.7 g | 20 × 30 × 4 |
| – | <a href="3_Adapter_B_color_sensor/Adapter_B_cover_plate_x1_BRIM.stl"><img src="images/Adapter_B_cover_plate.webp" width="110" alt="Adapter B cover plate"></a> | [Adapter B cover plate](3_Adapter_B_color_sensor/Adapter_B_cover_plate_x1_BRIM.stl) | 1 | brim 5 mm | 15m | 3.8 g | 8 × 50 × 19 |

### Enclosure

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 21 | <a href="4_Enclosure/Electronics_box_x1.stl"><img src="images/Electronics_box.webp" width="110" alt="Electronics box"></a> | [Electronics box](4_Enclosure/Electronics_box_x1.stl) | 1 | – | 13h 17m | 199.3 g | 211 × 199 × 64 |
| 22 | <a href="4_Enclosure/Breadboard_drawer_x1.stl"><img src="images/Breadboard_drawer.webp" width="110" alt="Breadboard drawer"></a> | [Breadboard drawer](4_Enclosure/Breadboard_drawer_x1.stl) | 1 | – | 3h 37m | 63 g | 160 × 193 × 57 |
| 23 | <a href="4_Enclosure/Lower_shell_x1.stl"><img src="images/Lower_shell.webp" width="110" alt="Lower shell"></a> | [Lower shell](4_Enclosure/Lower_shell_x1.stl) | 1 | – | 11h 16m | 166.9 g | 211 × 201 × 104 |
| 24 | <a href="4_Enclosure/Cable_channel_cover_x1.stl"><img src="images/Cable_channel_cover.webp" width="110" alt="Cable channel cover"></a> | [Cable channel cover](4_Enclosure/Cable_channel_cover_x1.stl) | 1 | – | 23m | 6.8 g | 104 × 25 × 3 |
| 25 | <a href="4_Enclosure/Upper_shell_x1.stl"><img src="images/Upper_shell.webp" width="110" alt="Upper shell"></a> | [Upper shell](4_Enclosure/Upper_shell_x1.stl) | 1 | – | 9h 23m | 161.3 g | 195 × 195 × 113 |
| 26 | <a href="4_Enclosure/Cup_door_x1_BRIM.stl"><img src="images/Cup_door.webp" width="110" alt="Cup door"></a> | [Cup door](4_Enclosure/Cup_door_x1_BRIM.stl) | 1 | brim 8 mm | 54m | 16.7 g | 80 × 47 × 70 |

### Spacers, rings and the motor plate

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 27 | <a href="5_Old_parts_unchanged/Upper_motor_plate_x1.stl"><img src="images/Upper_motor_plate.webp" width="110" alt="Upper motor plate"></a> | [Upper motor plate](5_Old_parts_unchanged/Upper_motor_plate_x1.stl) | 1 | – | 25m | 5.1 g | 56 × 42 × 4 |
| 28 | <a href="5_Old_parts_unchanged/Motor_spacer_19mm_x4_BRIM.stl"><img src="images/Motor_spacer_19mm.webp" width="110" alt="Motor spacer 19mm"></a> | [Motor spacer 19mm](5_Old_parts_unchanged/Motor_spacer_19mm_x4_BRIM.stl) | 4 | brim 5 mm | 34m | 1.8 g | 6 × 6 × 19 |
| 29 | <a href="5_Old_parts_unchanged/Disc_spacer_28mm_x6_BRIM.stl"><img src="images/Disc_spacer_28mm.webp" width="110" alt="Disc spacer 28mm"></a> | [Disc spacer 28mm](5_Old_parts_unchanged/Disc_spacer_28mm_x6_BRIM.stl) | 6 | brim 5 mm | 1h 18m | 4.6 g | 6 × 6 × 28 |
| 30 | <a href="5_Old_parts_unchanged/Retaining_ring_x3.stl"><img src="images/Retaining_ring.webp" width="110" alt="Retaining ring"></a> | [Retaining ring](5_Old_parts_unchanged/Retaining_ring_x3.stl) | 3 | – | 4m | 0.8 g | 15 × 15 × 2 |

## Measure before you print

The parts are made for these sizes. Check yours first.

| Part | Size |
|---|---|
| Clamp coupler | 25 mm long, 13.8 mm outer diameter, bores 5.0 and 6.8 mm. The 5 mm bore is 12.5 mm deep. The screw heads must stay inside the 13.8 mm. |
| Motor | NEMA 17, body 36.6 mm high without the round collar |
| LED disc | 25.8 mm diameter, 3 mm holes, 21 mm between the hole centres |
| Slot sensor | 6.2 × 11.8 mm, slot 3.9 mm |
| Breadboard | full size, 165 × 55 mm. A smaller one fits too. |

If something is tight:

- **Stubs on `Upper_disc` and `Coupler_cap`**: run a 5 mm drill through the hole by hand and sand the outside lightly.
- **Posts in the base plate**: the gap is 0.1 mm per side. Sand them if needed.

## Hardware

- 2 × NEMA 17 stepper motor, 36.6 mm body, 5 mm shaft
- 2 × clamp coupler, 5 to 6.8 mm
- 1 × slot sensor
- Camera and a 25.8 mm LED disc (adapter A), or a TCS34725 board (adapter B)

| Screws | Pieces |
|---|:-:|
| M3 × 40 with nut | 6 |
| M3 × 35 with nut | 4 |
| M3 × 12 with nut | 4 |
| M3 × 12 | 2 |
| M3 × 8 | 4 |
| M3 × 8, for the LED disc | 2 |
| 2.5 × 8 self-tapping, with 7 mm washer | 2 |

## Assembly

1. **Lower motor.** Stand it in the 2.6 mm recess of `Base_plate`, with the connector towards the channel that leads to the cable hole. Put the cable down through that hole. `Lower_motor_mount` goes over the motor. Screw it to the base plate with four M3 × 12, heads in the pockets under the base. The slot sensor goes into the tower on the motor mount.
2. **Carousel.** Put `Carousel_plate`, `Coupler_cap` and the clamp coupler on the lower motor shaft. Leave a gap of 1.5 mm between the motor collar and the carousel plate. `Sensor_flag` sits on the carousel plate and passes through the slot sensor when the carousel turns.
3. **Discs.** Slide `Lower_disc` into the slot of `Main_holder` **on the bench**, before the holder goes onto the posts. `Upper_disc`, the six disc spacers and `Lower_disc` turn together. Set the height so that the lower disc floats in the middle of its slot, with about 0.5 mm above and below.
4. **Upper motor.** It hangs under `Upper_motor_plate`, which sits on the four 19 mm motor spacers. Screw the plate to the motor with four M3 × 8.
5. **Adapter.** Slide adapter A or B into the holder bay from the outside until it clicks. With adapter B, put `Adapter_B_cover_plate` in first: push it up about 4 mm and drop it down.
6. **Cups.** Lift `Cup_door`, lift a cup by about 2 mm and pull it out.
7. **Enclosure.** `Upper_shell` and `Lower_shell` lift straight up. `Cable_channel_cover` slides up. `Breadboard_drawer` slides out sideways.

Next: [wiring](../README.md#wiring).
