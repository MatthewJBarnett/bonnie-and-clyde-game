# What the ten cost in the game
Written by `cost.py` from the exported files; how the versions are made: `levels.py`. Triangles; a material is a draw call (more with shadows). The hat is included.

|  | near | from 2.4 m | from 5 m | from 13 m | materials drawn, in the same order | pictures on disk | in the card, compressed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| clyde | 213,517 | 53,861 | 24,113 | 9,863 | 15 / 14 / 11 / 11 | 26 MB | 130 MB |
| bonnie | 194,718 | 51,554 | 23,243 | 9,204 | 14 / 13 / 10 / 10 | 21 MB | 108 MB |
| buck | 202,709 | 51,656 | 23,161 | 9,463 | 13 / 12 / 9 / 9 | 23 MB | 110 MB |
| blanche | 185,423 | 47,549 | 21,015 | 8,075 | 15 / 14 / 11 / 11 | 20 MB | 107 MB |
| dillinger | 213,337 | 54,859 | 24,116 | 9,865 | 15 / 14 / 11 / 11 | 26 MB | 130 MB |
| floyd | 214,263 | 53,973 | 24,123 | 9,863 | 15 / 14 / 11 / 11 | 26 MB | 130 MB |
| nelson | 213,515 | 53,855 | 24,113 | 9,865 | 15 / 14 / 11 / 11 | 26 MB | 130 MB |
| kelly | 207,159 | 52,436 | 23,432 | 9,562 | 14 / 13 / 10 / 10 | 24 MB | 114 MB |
| ma_barker | 196,593 | 51,867 | 23,313 | 9,204 | 14 / 13 / 10 / 10 | 19 MB | 108 MB |
| st_clair | 222,506 | 57,179 | 24,897 | 9,803 | 16 / 15 / 12 / 12 | 20 MB | 109 MB |

The hat has no lighter file: the importer makes them (50, 25 and 12 percent), which is counted here. "In the card" is a reckoning: one byte a pixel (BC7, BC5) and a third for the smaller copies.

## Near
|  | head and eyes | hair | brows, moustache | lashes | body | clothes | hat |
| --- | --- | --- | --- | --- | --- | --- | --- |
| clyde | 46,064 | 59,008 | 11,452 | 0 | 12,999 | jacket 27,999, shirt 9,999, shoes 7,500, tie 3,999, trousers 16,999, waistcoat 7,499 | 9,999 |
| bonnie | 47,984 | 59,016 | 11,220 | 0 | 12,999 | belt 1,000, shoes 7,500, skirt 18,000, stockings 3,000, top 24,000 | 9,999 |
| buck | 46,048 | 59,000 | 12,164 | 0 | 12,999 | jacket 27,999, shirt 10,000, shoes 7,500, trousers 16,999 | 10,000 |
| blanche | 48,064 | 59,004 | 12,372 | 0 | 13,000 | belt 636, boots 9,000, breeches 14,999, glasses 1,848, scarf 2,500, top 24,000 | - |
| dillinger | 46,080 | 52,192 | 18,068 | 0 | 13,000 | jacket 27,999, shirt 10,000, shoes 7,500, tie 4,000, trousers 17,000, waistcoat 7,498 | 10,000 |
| floyd | 46,096 | 59,008 | 12,164 | 0 | 13,000 | jacket 27,999, shirt 9,999, shoes 7,500, tie 3,999, trousers 17,000, waistcoat 7,499 | 9,999 |
| nelson | 46,064 | 59,000 | 11,452 | 0 | 13,000 | jacket 28,000, shirt 10,000, shoes 7,500, tie 4,000, trousers 16,999, waistcoat 7,500 | 10,000 |
| kelly | 46,128 | 59,008 | 12,524 | 0 | 13,000 | jacket 28,000, shirt 10,000, shoes 7,500, tie 3,999, trousers 17,000 | 10,000 |
| ma_barker | 48,256 | 59,004 | 12,836 | 0 | 12,999 | belt 1,000, shoes 7,500, skirt 17,999, stockings 3,000, top 23,999 | 10,000 |
| st_clair | 48,208 | 59,004 | 11,908 | 0 | 12,999 | belt 1,000, fur 27,104, shoes 7,500, skirt 17,999, stockings 2,784, top 24,000 | 10,000 |

## From 2.4 m
|  | head and eyes | hair | brows, moustache | lashes | body | clothes |
| --- | --- | --- | --- | --- | --- | --- |
| clyde | 13,378 | 14,406 | 1,280 | 0 | 3,399 | jacket 6,499, shirt 2,200, shoes 1,800, tie 700, trousers 3,600, waistcoat 1,600 |
| bonnie | 13,858 | 14,406 | 1,244 | 0 | 3,399 | belt 350, shoes 1,800, skirt 4,199, stockings 800, top 6,499 |
| buck | 13,374 | 14,399 | 1,386 | 0 | 3,400 | jacket 6,499, shirt 2,199, shoes 1,800, trousers 3,599 |
| blanche | 13,879 | 14,405 | 1,418 | 0 | 3,399 | belt 350, boots 2,200, breeches 3,800, glasses 699, scarf 900, top 6,499 |
| dillinger | 13,382 | 14,405 | 2,274 | 0 | 3,399 | jacket 6,499, shirt 2,200, shoes 1,800, tie 700, trousers 3,600, waistcoat 1,600 |
| floyd | 13,386 | 14,406 | 1,386 | 0 | 3,399 | jacket 6,500, shirt 2,199, shoes 1,800, tie 700, trousers 3,599, waistcoat 1,599 |
| nelson | 13,379 | 14,400 | 1,280 | 0 | 3,399 | jacket 6,499, shirt 2,199, shoes 1,800, tie 700, trousers 3,600, waistcoat 1,599 |
| kelly | 13,394 | 14,406 | 1,440 | 0 | 3,399 | jacket 6,499, shirt 2,199, shoes 1,800, tie 699, trousers 3,600 |
| ma_barker | 13,928 | 14,406 | 1,486 | 0 | 3,399 | belt 350, shoes 1,800, skirt 4,199, stockings 800, top 6,499 |
| st_clair | 13,915 | 14,405 | 1,348 | 0 | 3,399 | belt 350, fur 5,464, shoes 1,800, skirt 4,200, stockings 799, top 6,499 |

## From 5 m
|  | head and eyes | hair | brows, moustache | lashes | body | clothes |
| --- | --- | --- | --- | --- | --- | --- |
| clyde | 9,267 | 3,499 | 0 | 0 | 1,500 | jacket 2,999, shirt 900, shoes 800, tie 250, trousers 1,699, waistcoat 700 |
| bonnie | 9,747 | 3,500 | 0 | 0 | 1,500 | belt 149, shoes 799, skirt 1,800, stockings 350, top 2,899 |
| buck | 9,263 | 3,499 | 0 | 0 | 1,500 | jacket 3,000, shirt 900, shoes 800, trousers 1,699 |
| blanche | 9,767 | 3,500 | 0 | 0 | 1,500 | belt 150, boots 900, breeches 1,600, glasses 299, scarf 400, top 2,899 |
| dillinger | 9,271 | 3,499 | 0 | 0 | 1,500 | jacket 2,999, shirt 899, shoes 800, tie 249, trousers 1,699, waistcoat 700 |
| floyd | 9,275 | 3,500 | 0 | 0 | 1,500 | jacket 2,999, shirt 900, shoes 800, tie 250, trousers 1,700, waistcoat 700 |
| nelson | 9,267 | 3,500 | 0 | 0 | 1,499 | jacket 2,999, shirt 900, shoes 800, tie 250, trousers 1,699, waistcoat 699 |
| kelly | 9,284 | 3,500 | 0 | 0 | 1,499 | jacket 3,000, shirt 899, shoes 800, tie 250, trousers 1,700 |
| ma_barker | 9,816 | 3,499 | 0 | 0 | 1,500 | belt 150, shoes 800, skirt 1,799, stockings 349, top 2,900 |
| st_clair | 9,804 | 3,500 | 0 | 0 | 1,500 | belt 150, fur 1,596, shoes 799, skirt 1,799, stockings 349, top 2,900 |

## From 13 m
|  | head and eyes | hair | brows, moustache | lashes | body | clothes |
| --- | --- | --- | --- | --- | --- | --- |
| clyde | 3,218 | 1,499 | 0 | 0 | 699 | jacket 1,300, shirt 399, shoes 350, tie 100, trousers 800, waistcoat 299 |
| bonnie | 3,216 | 1,500 | 0 | 0 | 699 | belt 80, shoes 350, skirt 800, stockings 160, top 1,200 |
| buck | 3,217 | 1,499 | 0 | 0 | 700 | jacket 1,299, shirt 399, shoes 349, trousers 800 |
| blanche | 3,218 | 1,500 | 0 | 0 | 699 | belt 80, boots 400, breeches 700, glasses 100, scarf 179, top 1,199 |
| dillinger | 3,218 | 1,500 | 0 | 0 | 700 | jacket 1,299, shirt 399, shoes 350, tie 100, trousers 799, waistcoat 300 |
| floyd | 3,217 | 1,499 | 0 | 0 | 700 | jacket 1,299, shirt 399, shoes 350, tie 100, trousers 800, waistcoat 300 |
| nelson | 3,217 | 1,499 | 0 | 0 | 700 | jacket 1,300, shirt 400, shoes 350, tie 99, trousers 800, waistcoat 300 |
| kelly | 3,217 | 1,500 | 0 | 0 | 699 | jacket 1,300, shirt 399, shoes 349, tie 99, trousers 799 |
| ma_barker | 3,217 | 1,499 | 0 | 0 | 699 | belt 80, shoes 350, skirt 800, stockings 160, top 1,199 |
| st_clair | 3,217 | 1,499 | 0 | 0 | 699 | belt 80, fur 599, shoes 350, skirt 799, stockings 160, top 1,200 |

## Pictures
Each baked piece has three: colour, normal, and roughness with metal.

| piece | pixels | MB on disk, the three together, over all who wear it |
| --- | --- | --- |
| head | 4096 x 4096, 2048 x 2048 | 9.4 to 12.0 |
| top | 2048 x 2048 | 2.2 to 3.7 |
| jacket | 2048 x 2048 | 3.4 to 3.7 |
| body | 2048 x 2048 | 2.8 to 3.1 |
| skirt | 2048 x 2048 | 2.3 to 2.9 |
| trousers | 2048 x 2048 | 2.6 to 2.9 |
| breeches | 2048 x 2048 | 2.6 to 2.6 |
| waistcoat | 2048 x 2048 | 2.5 to 2.6 |
| shirt | 1024 x 1024 | 0.7 to 0.8 |
| boots | 1024 x 1024 | 0.7 to 0.7 |
| tie | 1024 x 1024 | 0.4 to 0.6 |
| hat | 1024 x 1024 | 0.3 to 0.5 |
| scarf | 1024 x 1024 | 0.5 to 0.5 |
| shoes | 1024 x 1024 | 0.4 to 0.5 |
| eyes | 1024 x 1024, 256 x 256 | 0.4 to 0.4 |
| hair | 1024 x 512 | 0.2 to 0.2 |
| hair_fur | 1024 x 512 | 0.2 to 0.2 |
| belt | 512 x 512 | 0.1 to 0.1 |
| stockings | 512 x 512 | 0.1 to 0.1 |
| hair_brow | 128 x 16, 64 x 16 | 0.0 to 0.0 |
| teeth | 64 x 16 | 0.0 to 0.0 |

## Still open
- Materials: 14, 11 and 11 in the lighter files instead of 12, 8 and 6. Every piece keeps its node and its material (docs/ASSETS.md), and there are no pictures in the lighter files, so materials cannot be put together. The way out would be one picture for all small pieces (tie, shirt, waistcoat, shoes) already in the near file.
- The painted brows are paler than the hairs: from 5 m on, where the hairs are gone, a face looks a little browless (`mF` in `figure.skin`).
- Nothing of this has been seen in the engine.
