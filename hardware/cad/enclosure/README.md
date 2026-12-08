# Enclosure files

The [ORBIT Compact enclosure](compact/README.md) has a 120 × 145 × 76 mm body and its own seven-part print set for the stacked six-AA holder.

The [six-AA enclosure](six-alkaline-aa/README.md) includes the editable Fusion assembly, STEP models, print files and fit checks for the bottom battery hatch and Mini-360 buck converter.

## Original USB enclosure

| Download | Contents |
| --- | --- |
| [ORBIT Fusion model](ORBIT.f3d) | Editable assembly with the shell and rear cover visible |
| [Inspection model](ORBIT-inspection.f3d) | The internal layout with shell and rear hidden |
| [STEP assembly](ORBIT-assembly.step) | Neutral assembly with reference electronics |
| [Printable parts](ORBIT-print-parts.zip) | Six STLs for the front, shell, rear, bezel, display carrier and controller tray |

![Enclosure internals](ORBIT-internals.png)

Individual STEP and STL files use millimetres and share assembly coordinates. Orient and drop each print part onto the bed. Check the delivered panel, board, cable and controls against the [assembly measurements](../../ASSEMBLY.md) before printing.

The supplied CAD validation recorded 413 healthy timeline features, six single-solid print parts, and zero detected interference among 17 rigid components. Mesh checks confirmed closed edges and a 256 mm printer envelope. Cable routing, physical fit and thermal performance require bench checks.

The Fusion scripts build or export the enclosure into `~/orbit-enclosure`. The editable archive contains the as-built design. The consolidated build script was syntax-checked and its output can differ in timeline detail. Run `CheckMeshes.py` from the parent of the exported `orbit-enclosure` directory to repeat the STL checks.
