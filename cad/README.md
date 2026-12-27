# 3D-printed parts

<img src="../docs/images/exploded.webp" width="100%" alt="Exploded view of the sorter in three stacks: the enclosure, the sorting head, and the carousel with the base. Each part has a number.">

All parts of the sorter are here. The numbers in the picture match the tables below. The orange parts turn with a motor, and the cups with them.

**A** is a stepper motor, **B** a clamp coupler, **C** the breadboard with the ESP32 and the drivers.

> [!TIP]
> Click a part in the tables to turn it around in GitHub's 3D viewer. [`Assembled_view_only.stl`](Assembled_view_only.stl) shows the whole machine with the shells cut open. It is only for looking, don't print it.

- [What to print](#what-to-print)
- [Print settings](#print-settings)
- [Strong parts in PETG](#strong-parts-in-petg)
- [Bambu Lab printers](#bambu-lab-printers)
- [Parts](#parts)
- [Measure before you print](#measure-before-you-print)
- [Hardware](#hardware)
- [Assembly](#assembly)

## What to print

Print folders 1, 4 and 5, and **one** of the two adapters:

| Adapter | Folder | For |
|:-:|---|---|
| **A** | `2_Adapter_A_camera` | A webcam and an LED disc. This is the default of the firmware, `ColorSensor::camera`. |
| **B** | `3_Adapter_B_color_sensor` | A TCS34725 colour sensor (21 × 21 mm board). Choose `ColorSensor::tcs34725` in the firmware. It was never tried with a real sensor, see the [battery version](../docs/battery-version.md). |

The folder `6_Example_SG90_adapter` is only an example for [another motor](../docs/other-motors.md). With NEMA 17 motors you don't need it.

For [your own sensor](../docs/own-sensor.md) there is no adapter. See if it fits into one of these two, or draw your own for the bay in `Main_holder`. The firmware setting is explained in [three ways to see the colour](../README.md#three-ways-to-see-the-colour).

All files together, with both adapters, take about **85 hours** and **1.3 kg** of filament. The strong parts in PETG add a few hours.

Print in this order, so you find a bad fit early:

1. `Coupler_cap` (about 1 hour). Check that it fits onto the clamp coupler and the motor shaft. This is the tightest fit in the whole build.
2. `Main_holder` and your adapter. Check that the adapter slides in and [clicks](#the-clicks-of-the-adapter).
3. The rest of the mechanism.
4. The enclosure last, once the mechanism works.

<details>
<summary><b>I already have an older version of this machine</b></summary>

- The parts in `5_Old_parts_unchanged` did not change. You can reuse yours.
- The old funnel can stay if it does not rub on `Main_holder`.
- `Base_plate` must be the new one. It has a recess for the 36.6 mm motor.
- `Main_holder` and `Adapter_A_body` are stronger now. The first ones cracked along the layers, so print these two again.
- The adapters click at the bottom **and at the top** now. That needs the new `Main_holder` **and** the new adapter. An old adapter also fits the new holder, but as loosely as before.
- `Adapter_A_body` has much stronger clicks now, and two finger tabs on top to take it out. **An adapter without these tabs is an older one**, so print it again. `Main_holder` did not change this time.
- `Adapter_A_body` holds the camera exactly upright now, at 90° to the floor, so it looks straight at the candy. The first one looked 16° up and saw only the top of the candy, the next one 3° up. The space for the camera has the same shape, and the LED and `LED_cover` fit as before.
- `Upper_disc` has no stub any more, it broke off too easily. The stub is on a part of its own now, `Upper_disc_hub`. Print both, they belong together.

</details>

## Print settings

| Setting | Value |
|---|---|
| Nozzle | 0.4 mm |
| Layer height | 0.2 mm |
| Perimeters | 3 |
| Infill | 15 %, gyroid |
| Wall generator | Arachne. The coupler stubs have walls of only 0.75 mm. |
| Material | PLA, but five parts need [PETG](#strong-parts-in-petg). PETG is also better for `Lower_motor_mount` and `Upper_motor_plate`, because the motors get warm. |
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
- **`Adapter_A_body`**: supports from the build plate only. The notch in one corner of the floor is there for them: the support goes up through it and holds the roof over the camera. After printing, take **every** piece of support out of the two side windows and away from the lower springs. The springs cannot move with support next to them.
- **`Funnel`**: supports from the build plate only. They are needed only under the arch next to the holder. If the slicer also fills the three post sockets, block it there.

In PrusaSlicer, untick *Don't support bridges* for `Main_holder` and `Adapter_A_body`. Otherwise the largest ceilings stay unsupported.

## Strong parts in PETG

Print these five in PETG: `Main_holder`, `Upper_disc_hub`, `Adapter_A_body`, `Adapter_B_body` and `Adapter_B_lid`. In PLA the layers did not hold together well enough, and the first holder and adapter cracked.

| Setting | Value |
|---|---|
| Perimeters | 5 |
| Infill | 100 %, rectilinear. Gyroid cannot do 100 %. |
| Nozzle | 240 to 250 °C |
| Bed | 75 to 85 °C |
| Part cooling fan | 20 to 30 %, up to 50 % only for bridges |
| Outer wall | 30 to 40 mm/s |
| Gap between support and part | 0.25 to 0.3 mm, because PETG sticks to supports |

A hot nozzle and little cooling matter more than the infill. Dry the filament if it has been open for a while.

Do not tilt the holder to make it stronger. The disc slot and the adapter bay would fill with supports that you cannot remove.

<details>
<summary><b>Save filament: solid only where it breaks</b></summary>

In Bambu Studio or OrcaSlicer you can leave the part at the normal infill and add a height range with 100 % infill and 6 walls:

| Part | Height |
|---|---|
| `Main_holder` | 10 to 26 mm |
| `Adapter_A_body` | 12 to 23 mm |

</details>

## Bambu Lab printers

[`Bambu_Lab_3MF/`](Bambu_Lab_3MF) has a ready project for every part, with the right number of copies, walls, infill, supports and brim. `Main_holder` and `Adapter_A_body` also have the solid zone from above.

1. Open the file with **File > Open Project**. *Import* drops the settings.
2. Pick your printer.
3. Pick a PETG filament for files that end in `_PETG`, and PLA for the rest.

Bambu Studio may say that it loads only the geometry. The settings of the part are still there, you can see them in the object list.

For every other printer use the STL files.

## Parts

Times and weights are PrusaSlicer estimates for all copies of a part, printed in PLA. In PETG with the settings above, `Main_holder` takes about 5 hours and 95 g, `Adapter_A_body` about 2 hours 40 minutes and 35 g, and `Adapter_B_body` 1 hour 20 minutes and 13 g.

### Mechanism

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 1 | <a href="1_Mechanism/Base_plate_x1.stl"><img src="images/Base_plate.webp" width="110" alt="Base plate"></a> | [Base plate](1_Mechanism/Base_plate_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Base_plate_x1.3mf)</sub> | 1 | – | 5&nbsp;h&nbsp;21&nbsp;min | 96.6&nbsp;g | 189&nbsp;×&nbsp;189&nbsp;×&nbsp;7 |
| 2 | <a href="1_Mechanism/Post_A_x1_BRIM.stl"><img src="images/Post_A.webp" width="110" alt="Post A"></a> | [Post A](1_Mechanism/Post_A_x1_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Post_A_x1.3mf)</sub> | 1 | brim&nbsp;5&nbsp;mm | 1&nbsp;h&nbsp;44&nbsp;min | 19.1&nbsp;g | 25&nbsp;×&nbsp;29&nbsp;×&nbsp;166 |
| 3 | <a href="1_Mechanism/Post_B_x1_BRIM.stl"><img src="images/Post_B.webp" width="110" alt="Post B"></a> | [Post B](1_Mechanism/Post_B_x1_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Post_B_x1.3mf)</sub> | 1 | brim&nbsp;5&nbsp;mm | 1&nbsp;h&nbsp;44&nbsp;min | 19.1&nbsp;g | 25&nbsp;×&nbsp;29&nbsp;×&nbsp;166 |
| 4 | <a href="1_Mechanism/Post_C_cable_holes_x1_BRIM.stl"><img src="images/Post_C_cable_holes.webp" width="110" alt="Post C cable holes"></a> | [Post C cable holes](1_Mechanism/Post_C_cable_holes_x1_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Post_C_cable_holes_x1.3mf)</sub> | 1 | brim&nbsp;5&nbsp;mm | 2&nbsp;h&nbsp;26&nbsp;min | 22.8&nbsp;g | 29&nbsp;×&nbsp;25&nbsp;×&nbsp;166 |
| 5 | <a href="1_Mechanism/Lower_motor_mount_x1.stl"><img src="images/Lower_motor_mount.webp" width="110" alt="Lower motor mount"></a> | [Lower motor mount](1_Mechanism/Lower_motor_mount_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Lower_motor_mount_x1.3mf)</sub> | 1 | – | 1&nbsp;h&nbsp;40&nbsp;min | 24.9&nbsp;g | 92&nbsp;×&nbsp;91&nbsp;×&nbsp;28 |
| 6 | <a href="1_Mechanism/Coupler_cap_x1.stl"><img src="images/Coupler_cap.webp" width="110" alt="Coupler cap"></a> | [Coupler cap](1_Mechanism/Coupler_cap_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Coupler_cap_x1.3mf)</sub> | 1 | – | 56&nbsp;min | 7.5&nbsp;g | 31&nbsp;×&nbsp;31&nbsp;×&nbsp;29 |
| 7 | <a href="1_Mechanism/Carousel_plate_x1.stl"><img src="images/Carousel_plate.webp" width="110" alt="Carousel plate"></a> | [Carousel plate](1_Mechanism/Carousel_plate_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Carousel_plate_x1.3mf)</sub> | 1 | – | 2&nbsp;h&nbsp;29&nbsp;min | 43.7&nbsp;g | 134&nbsp;×&nbsp;134&nbsp;×&nbsp;7 |
| 8 | <a href="1_Mechanism/Sensor_flag_x1.stl"><img src="images/Sensor_flag.webp" width="110" alt="Sensor flag"></a> | [Sensor flag](1_Mechanism/Sensor_flag_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Sensor_flag_x1.3mf)</sub> | 1 | – | 3&nbsp;min | 0.2&nbsp;g | 10&nbsp;×&nbsp;5&nbsp;×&nbsp;12 |
| 9 | <a href="1_Mechanism/Cup_x6.stl"><img src="images/Cup.webp" width="110" alt="Cup"></a> | [Cup](1_Mechanism/Cup_x6.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Cup_x6.3mf)</sub> | 6 | – | 4&nbsp;h&nbsp;06&nbsp;min | 65.8&nbsp;g | 46&nbsp;×&nbsp;46&nbsp;×&nbsp;40 |
| 10 | <a href="1_Mechanism/Outlet_chute_x1_BRIM.stl"><img src="images/Outlet_chute.webp" width="110" alt="Outlet chute"></a> | [Outlet chute](1_Mechanism/Outlet_chute_x1_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Outlet_chute_x1.3mf)</sub> | 1 | brim&nbsp;5&nbsp;mm | 30&nbsp;min | 5.7&nbsp;g | 28&nbsp;×&nbsp;47&nbsp;×&nbsp;21 |
| 11 | <a href="1_Mechanism/Main_holder_x1_SUPPORTS.stl"><img src="images/Main_holder.webp" width="110" alt="Main holder"></a> | [Main holder](1_Mechanism/Main_holder_x1_SUPPORTS.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Main_holder_x1_PETG.3mf)</sub> | 1 | PETG, supports | 3&nbsp;h&nbsp;31&nbsp;min | 52.5&nbsp;g | 165&nbsp;×&nbsp;154&nbsp;×&nbsp;47 |
| 12 | <a href="1_Mechanism/Lower_disc_x1.stl"><img src="images/Lower_disc.webp" width="110" alt="Lower disc"></a> | [Lower disc](1_Mechanism/Lower_disc_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Lower_disc_x1.3mf)</sub> | 1 | – | 1&nbsp;h&nbsp;35&nbsp;min | 25.3&nbsp;g | 140&nbsp;×&nbsp;140&nbsp;×&nbsp;3 |
| 13 | <a href="1_Mechanism/Upper_disc_x1.stl"><img src="images/Upper_disc.webp" width="110" alt="Upper disc"></a> | [Upper disc](1_Mechanism/Upper_disc_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Upper_disc_x1.3mf)</sub> | 1 | – | 3&nbsp;h&nbsp;53&nbsp;min | 61&nbsp;g | 139&nbsp;×&nbsp;139&nbsp;×&nbsp;9 |
| – | <a href="1_Mechanism/Upper_disc_hub_x1.stl"><img src="images/Upper_disc_hub.webp" width="110" alt="Upper disc hub"></a> | [Upper disc hub](1_Mechanism/Upper_disc_hub_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Upper_disc_hub_x1_PETG.3mf)</sub> | 1 | PETG | about&nbsp;20&nbsp;min | about&nbsp;4&nbsp;g | 17&nbsp;×&nbsp;57&nbsp;×&nbsp;16 |
| 14 | <a href="1_Mechanism/Ring_x1.stl"><img src="images/Ring.webp" width="110" alt="Ring"></a> | [Ring](1_Mechanism/Ring_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Ring_x1.3mf)</sub> | 1 | – | 1&nbsp;h&nbsp;13&nbsp;min | 19.6&nbsp;g | 149&nbsp;×&nbsp;148&nbsp;×&nbsp;7 |
| 15 | <a href="1_Mechanism/Funnel_x1_SUPPORTS.stl"><img src="images/Funnel.webp" width="110" alt="Funnel"></a> | [Funnel](1_Mechanism/Funnel_x1_SUPPORTS.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/1_Mechanism/Funnel_x1.3mf)</sub> | 1 | supports | 8&nbsp;h&nbsp;44&nbsp;min | 150.7&nbsp;g | 189&nbsp;×&nbsp;189&nbsp;×&nbsp;70 |

### Adapter A: camera

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 16 | <a href="2_Adapter_A_camera/Adapter_A_body_x1_SUPPORTS.stl"><img src="images/Adapter_A_body.webp" width="110" alt="Adapter A body"></a> | [Adapter A body](2_Adapter_A_camera/Adapter_A_body_x1_SUPPORTS.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/2_Adapter_A_camera/Adapter_A_body_x1_PETG.3mf)</sub> | 1 | PETG, supports | about&nbsp;2&nbsp;h | about&nbsp;25&nbsp;g | 49&nbsp;×&nbsp;41&nbsp;×&nbsp;45 |
| 17 | <a href="2_Adapter_A_camera/LED_cover_x1.stl"><img src="images/LED_cover.webp" width="110" alt="LED cover"></a> | [LED cover](2_Adapter_A_camera/LED_cover_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/2_Adapter_A_camera/LED_cover_x1.3mf)</sub> | 1 | – | 5&nbsp;min | 1.1&nbsp;g | 25&nbsp;×&nbsp;26&nbsp;×&nbsp;3 |

### Adapter B: colour sensor

Print these only if you use the colour sensor instead of the camera. They are not in the picture.

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| – | <a href="3_Adapter_B_color_sensor/Adapter_B_body_x1.stl"><img src="images/Adapter_B_body.webp" width="110" alt="Adapter B body"></a> | [Adapter B body](3_Adapter_B_color_sensor/Adapter_B_body_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/3_Adapter_B_color_sensor/Adapter_B_body_x1_PETG.3mf)</sub> | 1 | PETG | 1&nbsp;h&nbsp;06&nbsp;min | 12.4&nbsp;g | 38&nbsp;×&nbsp;41&nbsp;×&nbsp;27 |
| – | <a href="3_Adapter_B_color_sensor/Adapter_B_lid_x1.stl"><img src="images/Adapter_B_lid.webp" width="110" alt="Adapter B lid"></a> | [Adapter B lid](3_Adapter_B_color_sensor/Adapter_B_lid_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/3_Adapter_B_color_sensor/Adapter_B_lid_x1_PETG.3mf)</sub> | 1 | PETG | 7&nbsp;min | 1.7&nbsp;g | 20&nbsp;×&nbsp;30&nbsp;×&nbsp;4 |
| – | <a href="3_Adapter_B_color_sensor/Adapter_B_cover_plate_x1_BRIM.stl"><img src="images/Adapter_B_cover_plate.webp" width="110" alt="Adapter B cover plate"></a> | [Adapter B cover plate](3_Adapter_B_color_sensor/Adapter_B_cover_plate_x1_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/3_Adapter_B_color_sensor/Adapter_B_cover_plate_x1.3mf)</sub> | 1 | brim&nbsp;5&nbsp;mm | 15&nbsp;min | 3.8&nbsp;g | 8&nbsp;×&nbsp;50&nbsp;×&nbsp;19 |

### Enclosure

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 21 | <a href="4_Enclosure/Electronics_box_x1.stl"><img src="images/Electronics_box.webp" width="110" alt="Electronics box"></a> | [Electronics box](4_Enclosure/Electronics_box_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/4_Enclosure/Electronics_box_x1.3mf)</sub> | 1 | – | 13&nbsp;h&nbsp;17&nbsp;min | 199.3&nbsp;g | 211&nbsp;×&nbsp;199&nbsp;×&nbsp;64 |
| 22 | <a href="4_Enclosure/Breadboard_drawer_x1.stl"><img src="images/Breadboard_drawer.webp" width="110" alt="Breadboard drawer"></a> | [Breadboard drawer](4_Enclosure/Breadboard_drawer_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/4_Enclosure/Breadboard_drawer_x1.3mf)</sub> | 1 | – | 3&nbsp;h&nbsp;37&nbsp;min | 63&nbsp;g | 160&nbsp;×&nbsp;193&nbsp;×&nbsp;57 |
| 23 | <a href="4_Enclosure/Lower_shell_x1.stl"><img src="images/Lower_shell.webp" width="110" alt="Lower shell"></a> | [Lower shell](4_Enclosure/Lower_shell_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/4_Enclosure/Lower_shell_x1.3mf)</sub> | 1 | – | 11&nbsp;h&nbsp;16&nbsp;min | 166.9&nbsp;g | 211&nbsp;×&nbsp;201&nbsp;×&nbsp;104 |
| 24 | <a href="4_Enclosure/Cable_channel_cover_x1.stl"><img src="images/Cable_channel_cover.webp" width="110" alt="Cable channel cover"></a> | [Cable channel cover](4_Enclosure/Cable_channel_cover_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/4_Enclosure/Cable_channel_cover_x1.3mf)</sub> | 1 | – | 23&nbsp;min | 6.8&nbsp;g | 104&nbsp;×&nbsp;25&nbsp;×&nbsp;3 |
| 25 | <a href="4_Enclosure/Upper_shell_x1.stl"><img src="images/Upper_shell.webp" width="110" alt="Upper shell"></a> | [Upper shell](4_Enclosure/Upper_shell_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/4_Enclosure/Upper_shell_x1.3mf)</sub> | 1 | – | 9&nbsp;h&nbsp;23&nbsp;min | 161.3&nbsp;g | 195&nbsp;×&nbsp;195&nbsp;×&nbsp;113 |
| 26 | <a href="4_Enclosure/Cup_door_x1_BRIM.stl"><img src="images/Cup_door.webp" width="110" alt="Cup door"></a> | [Cup door](4_Enclosure/Cup_door_x1_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/4_Enclosure/Cup_door_x1.3mf)</sub> | 1 | brim&nbsp;8&nbsp;mm | 54&nbsp;min | 16.7&nbsp;g | 80&nbsp;×&nbsp;47&nbsp;×&nbsp;70 |

### Spacers, rings and the motor plate

| No. | | Part | Copies | Extra settings | Time | Filament | Size (mm) |
|:-:|:-:|---|:-:|---|--:|--:|---|
| 27 | <a href="5_Old_parts_unchanged/Upper_motor_plate_x1.stl"><img src="images/Upper_motor_plate.webp" width="110" alt="Upper motor plate"></a> | [Upper motor plate](5_Old_parts_unchanged/Upper_motor_plate_x1.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/5_Old_parts_unchanged/Upper_motor_plate_x1.3mf)</sub> | 1 | – | 25&nbsp;min | 5.1&nbsp;g | 56&nbsp;×&nbsp;42&nbsp;×&nbsp;4 |
| 28 | <a href="5_Old_parts_unchanged/Motor_spacer_19mm_x4_BRIM.stl"><img src="images/Motor_spacer_19mm.webp" width="110" alt="Motor spacer 19mm"></a> | [Motor spacer 19mm](5_Old_parts_unchanged/Motor_spacer_19mm_x4_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/5_Old_parts_unchanged/Motor_spacer_19mm_x4.3mf)</sub> | 4 | brim&nbsp;5&nbsp;mm | 34&nbsp;min | 1.8&nbsp;g | 6&nbsp;×&nbsp;6&nbsp;×&nbsp;19 |
| 29 | <a href="5_Old_parts_unchanged/Disc_spacer_28mm_x6_BRIM.stl"><img src="images/Disc_spacer_28mm.webp" width="110" alt="Disc spacer 28mm"></a> | [Disc spacer 28mm](5_Old_parts_unchanged/Disc_spacer_28mm_x6_BRIM.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/5_Old_parts_unchanged/Disc_spacer_28mm_x6.3mf)</sub> | 6 | brim&nbsp;5&nbsp;mm | 1&nbsp;h&nbsp;18&nbsp;min | 4.6&nbsp;g | 6&nbsp;×&nbsp;6&nbsp;×&nbsp;28 |
| 30 | <a href="5_Old_parts_unchanged/Retaining_ring_x3.stl"><img src="images/Retaining_ring.webp" width="110" alt="Retaining ring"></a> | [Retaining ring](5_Old_parts_unchanged/Retaining_ring_x3.stl)<br><sub>[Bambu 3MF](Bambu_Lab_3MF/5_Old_parts_unchanged/Retaining_ring_x3.3mf)</sub> | 3 | – | 4&nbsp;min | 0.8&nbsp;g | 15&nbsp;×&nbsp;15&nbsp;×&nbsp;2 |

## Measure before you print

The parts are made for these sizes. Check yours first.

| Part | Size |
|---|---|
| Clamp coupler | 25 mm long, 13.8 mm outer diameter, bores 5.0 and 6.8 mm. The 5 mm bore is 12.5 mm deep. The screw heads must stay inside the 13.8 mm. |
| Motor | NEMA 17, body 36.6 mm high without the round collar. For any other motor see [use another motor](../docs/other-motors.md). |
| LED disc | 25.8 mm diameter, 3 mm holes, 21 mm between the hole centres |
| Slot sensor | 6.2 × 11.8 mm, slot 3.9 mm. By its datasheet a TCST1103 (6.3 × 11.9 mm, slot 3.1 mm) fits too: the pocket is 6.6 × 12.2 mm and the flag 1.4 mm thick. |
| Breadboard | full size, 165 × 55 mm. A smaller one fits too. |

If something is tight:

- **Stubs on `Upper_disc_hub` and `Coupler_cap`**: run a 5 mm drill into the hole by hand and sand the outside lightly. Both holes are closed at the end.
- **`Upper_disc_hub` in the disc**: sand the six small ribs on its sides. They only take away the play.
- **Posts in the base plate**: the gap is 0.1 mm per side. Sand them if needed.

## Hardware

- 2 × NEMA 17 stepper motor, 36.6 mm body, 5 mm shaft, or [another motor](../docs/other-motors.md) with an adapter
- 2 × clamp coupler, 5 to 6.8 mm
- 1 × slot sensor, for example a TCST1103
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

1. **Lower motor.** Stand it in the 2.6 mm recess of `Base_plate`, with the connector towards the channel that leads to the cable hole. Put the cable down through that hole. `Lower_motor_mount` goes over the motor. Screw it to the base plate with four M3 × 12, heads in the pockets under the base. The slot sensor goes into the tower on the motor mount. Its legs and wires go down through the hole in the tower.
2. **Carousel.** Put `Carousel_plate`, `Coupler_cap` and the clamp coupler on the lower motor shaft. Leave a gap of 1.5 mm between the motor collar and the carousel plate. `Sensor_flag` sits on the carousel plate and passes through the slot sensor when the carousel turns.
3. **Discs.** Slide `Lower_disc` into the slot of `Main_holder` **on the bench**, before the holder goes onto the posts. `Upper_disc`, the six disc spacers and `Lower_disc` turn together. Put the clamp coupler on the motor shaft, set the upper disc on it and push `Upper_disc_hub` from above through the disc into the coupler, until it is flush with the disc. Keep it pressed down while you tighten the coupler. Set the height so that the lower disc floats in the middle of its slot, with about 0.5 mm above and below. To take the disc off, loosen the coupler and lift the disc. The hub comes with it, then push it out from below.
4. **Upper motor.** It hangs under `Upper_motor_plate`, which sits on the four 19 mm motor spacers. Screw the plate to the motor with four M3 × 8.
5. **Adapter.** Push adapter A or B into the holder bay from the outside until all four [clicks](#the-clicks-of-the-adapter) are in and it sits flat on the holder. Adapter A needs a firm push, so hold `Main_holder` from behind with your other hand. With adapter B, put `Adapter_B_cover_plate` in first: push it up about 4 mm and drop it down. How the sensor board goes into adapter B is described in the [battery version](../docs/battery-version.md#the-sensor-in-the-machine).
6. **Cups.** Lift `Cup_door`, lift a cup by about 2 mm and pull it out.
7. **Enclosure.** `Upper_shell` and `Lower_shell` lift straight up. `Cable_channel_cover` slides up. `Breadboard_drawer` slides out sideways.

### The clicks of the adapter

<img src="images/clicks.webp" width="100%" alt="Adapter A with orange hooks at the top and orange springs at the bottom, Main_holder with the matching orange notches, and adapter A with two blue arrows that press its two tabs together.">

Both adapters hold on to `Main_holder` with four clicks: one at the top and one at the bottom of each side.

**Adapter A**

- **Putting it in:** push it in firmly until it sits flat on the holder. It takes about 55 N, like the weight of 5.5 kg.
- **Taking it out:** lift off `Upper_shell`. Press both tabs together, keep them pressed and pull. The lower springs still hold on, so rock it to the left and right while you pull. Then they let go one after the other.
- **Never pull without pressing the tabs.** The upper hooks lock. They break before they let go.
- **It does not go in all the way?** Look for leftover support around the lower springs and clean the slanted gaps under the upper hooks. The clicks need this space to move.
- **It is still loose?** Check that your adapter has the two tabs. Older ones don't have them.

The forces come from a simulation, not from a printed part.

**Adapter B** still has the smaller clicks. Pull it straight out, and rock it a little if it holds on.

Next: [wiring](../README.md#wiring).
