# Mechanical

Payload layout in **FreeCAD** with the **KiCad StepUp** workbench.

| Folder | Contents |
| --- | --- |
| `stratoscout-1-payload/` | Foam box, battery pack, carrier board (STEP from KiCad), camera window, antenna exit |

Workflow:
1. In KiCad: File → Export → STEP of `hardware/stratoscout-1-tracker`.
2. In FreeCAD: import the STEP with KiCad StepUp, model the box around it.
3. Check clearances, the camera field of view and the antenna route; feed changes back to the board outline in KiCad.
