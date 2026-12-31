## The lighter versions
`finish.py` writes `SourceArt/cast_lod/<id>/lod1.glb` and `lod2.glb` beside `SourceArt/cast/<id>/body.glb` in the same run.
- **Near**: every piece trimmed before its pictures are painted. The head is modelled finely (138,000 triangles), and what a mesh of a quarter of that cannot hold is in its normal map.
- **From 3 m** (`lod1`): the head keeps its nine expressions; no cornea and no wet line; a sixth of the strands of hair or so, wider, on a dark closed skin (`hairlevel1`); a third of the brow and lash hairs (`facehair`).
- **From 10 m** (`lod2`): no expressions, no teeth; hair is one closed shell in one colour (`hairlevel2`, material `cloth_shell`).
- Names of nodes and materials are those of the near file, without pictures, as for the townspeople. New nodes: `facehair`, `hairlevel1`, `hairlevel2`.

## What the importer still does instead (nothing of this is wired up yet)
Today `characters.py` lets the engine reduce head, body and clothes itself (50, 25 and 12 percent) and `people_glb.py` thins the hair: brows and lashes never get lighter. To use the files above:
1. `characters.ready_levels`: accept the folder `cast` too and look in `cast_lod`. `is_one` has to stay false for the ten: they keep their pieces.
2. `people_glb.prepare`: when the two files are there, make no `hairlevel1` and `hairlevel2` of its own; import those two nodes from `lod1.glb` and `lod2.glb` (`people_glb.single`) as meshes beside `hair_<id>`.
3. `characters.thin_out`: hand the files on for every piece except those whose name begins with `hair`. `facehair` is in both files.
4. The levels change at 0.5 and 0.17 of the height of the picture, as for the townspeople: about 3 m and 9 m for a view of 90 degrees. All pieces of a person should change together, by the size of the person and not of the piece.
