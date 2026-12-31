"""Furniture, lamps and use markers for every kind of room. Pure Python.

Things against a wall keep clear of doors and (when tall) of windows. After a room is filled, a walk test on a 0.25 m grid makes
sure that every door and every marker can still be reached; pieces that break it are taken out again, last ones first.
"""
import math

# name: width along the wall, depth, height, blocks walking. Names are those of SourceArt/furniture and SourceArt/props where they exist.
ITEMS = {
    # shops
    'counter_shop': (1.88, 0.75, 0.92, 1), 'counter_glass': (1.64, 0.61, 1.6, 1), 'counter_lunch': (1.82, 0.68, 1.09, 1), 'shelf_goods': (1.8, 0.45, 2.3, 1), 'shelf_dry': (1.73, 0.38, 2.25, 1), 'shelf_tools': (1.73, 0.38, 2.25, 1),
    'shelf_bottles': (1.73, 0.38, 2.25, 1), 'shelf_drugs': (1.73, 0.39, 2.25, 1), 'shelf_shoes': (1.8, 0.4, 2.1, 1), 'table_display': (1.64, 0.83, 0.99, 1), 'barrel_goods': (0.6, 0.6, 0.9, 1), 'sack_stack': (1.67, 0.84, 0.64, 1),
    'rack_clothes': (1.6, 0.6, 1.6, 1), 'dress_form': (0.5, 0.5, 1.6, 1), 'gun_rack': (1.6, 0.35, 1.9, 1), 'mirror_tall': (0.7, 0.25, 1.8, 1), 'cash_register': (0.61, 0.47, 0.66, 0), 'scale_counter': (0.35, 0.34, 0.56, 0),
    'icebox_soda': (1.2, 0.7, 0.95, 1), 'meat_case': (1.8, 0.8, 1.2, 1), 'coffee_grinder': (0.49, 0.51, 0.59, 0), 'candy_jars': (0.8, 0.25, 0.3, 0), 'sewing_table': (0.94, 0.46, 1.09, 1), 'barber_chair': (0.75, 1.1, 1.2, 1),
    'barber_station': (1.4, 0.4, 2.0, 1), 'pool_table': (2.59, 1.47, 0.88, 1), 'cue_rack': (0.8, 0.12, 1.3, 0), 'washing_machine': (1.42, 0.72, 1.1, 1), 'ironing_table': (1.63, 0.83, 0.99, 1),
    # bank and office
    'teller_cage': (1.56, 0.81, 2.27, 1), 'bank_vault_door': (3.09, 0.95, 2.73, 0), 'safe': (0.8, 0.8, 1.09, 1), 'safe_small': (0.56, 0.6, 0.69, 1), 'deposit_boxes': (1.5, 0.45, 2.1, 1), 'desk_banker': (1.62, 0.89, 0.77, 1),
    'desk_plain': (1.47, 0.81, 1.08, 1), 'chair_office': (0.63, 0.61, 0.88, 0), 'chair_wood': (0.44, 0.52, 0.92, 0), 'filing_cabinet': (0.51, 0.75, 1.36, 1), 'writing_stand': (1.57, 0.67, 1.31, 1), 'bench_wood': (1.82, 0.6, 0.94, 1),
    'telephone_desk': (0.2, 0.18, 0.32, 0), 'telephone_wall': (0.38, 0.32, 0.69, 0), 'typewriter': (0.43, 0.37, 0.39, 0), 'coat_stand': (0.74, 0.59, 1.87, 1), 'clock_wall': (0.4, 0.1, 0.7, 0), 'map_wall': (0.9, 0.03, 0.65, 0),
    'bookcase': (0.9, 0.36, 1.44, 1), 'printing_press': (2.4, 1.5, 1.8, 1), 'type_case': (1.0, 0.6, 1.2, 1), 'linotype': (1.6, 1.5, 2.1, 1), 'radio_desk': (1.4, 0.7, 1.4, 1), 'microphone_stand': (0.4, 0.4, 1.6, 0),
    # food and drink
    'bar_counter': (2.42, 0.83, 1.07, 1), 'back_bar': (2.68, 0.53, 2.42, 1), 'bar_stool': (0.41, 0.4, 0.79, 0), 'booth': (1.92, 1.13, 1.23, 1), 'table_round': (0.97, 0.96, 0.74, 1), 'table_square': (0.97, 0.96, 0.74, 1), 'table_dining': (1.7, 0.95, 0.76, 1),
    'table_poker': (1.25, 1.24, 0.84, 1), 'jukebox_phonograph': (0.66, 0.64, 1.62, 1), 'piano_upright': (1.57, 0.63, 1.52, 1), 'drum_kit': (1.6, 1.4, 1.1, 1), 'coffee_urn': (0.45, 0.4, 0.75, 0), 'pie_case': (0.7, 0.45, 0.6, 0), 'slot_machine': (0.48, 0.47, 0.68, 1),
    'roulette_table': (2.58, 1.22, 1.0, 1),
    # home
    'stove_kitchen': (1.32, 0.81, 2.66, 1), 'stove_pot': (0.6, 0.6, 1.0, 1), 'icebox': (0.77, 0.59, 1.26, 1), 'sink_kitchen': (1.27, 0.57, 1.08, 1), 'cupboard': (1.23, 0.74, 1.8, 1), 'table_kitchen': (1.42, 0.85, 0.76, 1), 'bed_double': (1.57, 2.15, 1.25, 1),
    'bed_single': (1.54, 2.08, 1.43, 1), 'cot': (0.78, 1.96, 0.57, 1), 'bunk_double': (0.95, 2.0, 1.8, 1), 'mattress_floor': (1.0, 1.9, 0.2, 1), 'dresser': (1.15, 0.55, 1.68, 1), 'wardrobe': (1.3, 0.69, 2.01, 1), 'nightstand': (0.5, 0.43, 0.85, 1),
    'washstand': (0.64, 0.51, 0.91, 1), 'sofa': (2.03, 0.94, 0.95, 1), 'armchair': (0.95, 0.94, 0.95, 1), 'rocking_chair': (0.61, 0.94, 1.17, 1), 'radio_cabinet': (0.73, 0.41, 1.16, 1), 'side_table': (0.5, 0.5, 0.65, 1), 'fireplace': (1.92, 0.75, 1.54, 1),
    'rug': (2.4, 1.7, 0.02, 0), 'picture_frame': (0.5, 0.04, 0.6, 0), 'mirror_wall': (0.5, 0.04, 0.7, 0), 'calendar_wall': (0.26, 0.02, 0.39, 0), 'bathtub': (0.81, 1.6, 0.63, 1), 'toilet': (0.7, 0.66, 2.12, 1), 'sink_bath': (0.64, 0.51, 0.91, 1),
    'lamp_table': (0.35, 0.35, 0.55, 0), 'lamp_floor': (0.4, 0.4, 1.7, 1), 'lamp_oil': (0.18, 0.18, 0.4, 0), 'clutter_kitchen': (0.6, 0.4, 0.3, 0), 'clutter_papers': (0.5, 0.35, 0.12, 0), 'clutter_bottles': (0.4, 0.3, 0.3, 0),
    'clutter_plates': (0.7, 0.45, 0.12, 0), 'trunk': (1.04, 0.56, 0.55, 1), 'shelf_wall': (1.0, 0.25, 0.4, 0), 'bookshelf_low': (1.1, 0.3, 1.1, 1), 'washtub': (0.65, 0.65, 0.35, 1), 'curtain_line': (2.0, 0.05, 1.9, 0), 'newspapers_wall': (2.0, 0.02, 2.0, 0),
    # work and storage
    'workbench': (2.02, 0.95, 1.21, 1), 'tool_board': (1.6, 0.1, 1.1, 0), 'tyre_stack': (0.83, 0.8, 0.45, 1), 'oil_drum': (0.6, 0.6, 0.9, 1), 'engine_hoist': (2.42, 1.36, 2.2, 1), 'crate': (0.9, 0.7, 0.65, 1), 'crate_stack': (1.5, 1.0, 1.5, 1),
    'barrel': (0.62, 0.62, 0.9, 1), 'shelf_storage': (1.73, 0.39, 2.25, 1), 'hand_truck': (0.5, 0.5, 1.3, 1), 'cotton_bale': (1.4, 0.8, 0.8, 1), 'hay_stack': (1.6, 1.1, 1.2, 1), 'stall': (2.4, 0.15, 1.5, 1), 'feed_bin': (1.05, 0.74, 0.8, 1),
    'tack_wall': (1.2, 0.25, 1.2, 0), 'plough': (1.5, 0.8, 0.9, 1), 'still_pot': (1.6, 1.2, 1.9, 1), 'mash_barrels': (1.4, 0.7, 1.0, 1), 'jug_row': (0.9, 0.25, 0.3, 0), 'coal_heap': (1.5, 1.2, 0.7, 1), 'furnace': (1.2, 1.2, 1.9, 1),
    'gin_stand': (2.2, 1.4, 2.2, 1), 'saw_table': (3.0, 1.4, 1.1, 1), 'ammo_crates': (1.2, 0.6, 0.7, 1), 'locker': (0.9, 0.5, 1.9, 1), 'rifle_rack': (1.8, 0.45, 1.5, 1), 'coffin': (0.7, 2.0, 0.55, 1),
    # models with a name of their own, used where a trade has them (world_buildings_furnish.better)
    'tire_rack': (2.0, 0.75, 0.97, 1), 'gas_welder': (0.74, 0.55, 1.46, 1), 'oil_cabinet': (0.56, 0.5, 1.27, 1), 'tool_wall': (1.62, 0.09, 0.9, 0), 'clutter_workbench': (1.52, 0.85, 0.34, 0), 'milk_can': (0.42, 0.34, 0.63, 1), 'grindstone': (0.55, 0.74, 0.93, 1),
    'sack_flour': (0.5, 0.8, 0.23, 1), 'crate_small': (0.55, 0.34, 0.28, 0), 'crate_large': (1.15, 0.82, 0.82, 1), 'clock_mantel': (0.4, 0.13, 0.23, 0), 'radio_cathedral': (0.43, 0.36, 0.49, 0), 'sofa_leather': (1.93, 0.93, 0.92, 1), 'desk_mahogany': (1.88, 1.0, 0.78, 1),
    'paper_tirechart': (0.42, 0.02, 0.59, 0), 'picture_diploma': (0.43, 0.02, 0.34, 0), 'walking_plow': (0.63, 2.4, 0.9, 1), 'newspapers': (0.74, 0.5, 0.17, 0), 'clutter_dresser': (0.7, 0.39, 0.17, 0), 'chair_ladder': (0.47, 0.46, 1.06, 0), 'phonograph_horn': (0.57, 0.67, 0.91, 0),
    # what lies on the shelves
    'cartons': (0.32, 0.18, 0.22, 0), 'good_bottle_oil': (0.09, 0.09, 0.33, 0), 'good_box_shells': (0.11, 0.07, 0.07, 0), 'good_jar_mason': (0.09, 0.09, 0.17, 0), 'lantern_barn': (0.21, 0.18, 0.34, 0), 'good_lunch_pail': (0.25, 0.16, 0.21, 0),
    'good_box_soap': (0.15, 0.06, 0.21, 0), 'good_box_starch': (0.11, 0.05, 0.17, 0), 'suitcase': (0.65, 0.23, 0.48, 0), 'good_box_match': (0.13, 0.07, 0.07, 0),
    # public
    'pew': (2.25, 0.67, 0.95, 1), 'pulpit': (1.04, 0.95, 1.24, 1), 'altar_table': (1.52, 0.66, 1.28, 1), 'judge_bench': (2.6, 1.1, 1.6, 1), 'witness_stand': (1.1, 1.1, 1.1, 1), 'jury_box': (3.2, 1.6, 1.0, 1), 'rail_low': (2.0, 0.12, 0.85, 1),
    'theatre_seats': (2.19, 0.63, 0.97, 1), 'movie_screen': (6.0, 0.2, 3.6, 1), 'projector': (0.51, 0.92, 1.85, 1), 'ticket_window': (1.5, 0.8, 2.2, 1), 'waiting_bench': (1.82, 0.6, 0.94, 1), 'departures_board': (2.2, 0.15, 1.4, 0),
    'cell_bunk': (1.92, 0.75, 1.6, 1), 'cell_toilet': (0.4, 0.55, 0.45, 1), 'hospital_bed': (1.07, 2.13, 1.14, 1), 'screen_folding': (1.71, 0.28, 1.78, 1), 'medicine_cabinet': (0.76, 0.45, 1.62, 1), 'operating_table': (0.65, 1.97, 1.01, 1),
    'boxing_ring': (5.0, 5.0, 1.4, 1), 'punch_bag': (0.45, 0.45, 1.6, 1), 'bath_plunge': (3.0, 2.0, 0.6, 1), 'massage_table': (0.75, 1.9, 0.8, 1), 'desk_front': (2.4, 0.8, 1.15, 1), 'key_rack': (1.2, 0.2, 1.0, 0), 'luggage': (0.67, 0.24, 0.48, 1),
    'flag_stand': (0.4, 0.4, 2.2, 1), 'market_stall': (2.5, 1.5, 2.3, 1), 'poster': (0.58, 0.02, 0.82, 0), 'wanted_board': (0.3, 0.02, 0.38, 0), 'switchboard': (1.6, 0.8, 1.7, 1), 'spittoon': (0.31, 0.3, 0.21, 0),
}

# 1930s lamps give about 11 lumens per watt. name: lumens, kelvin, reach in metres, drop below the ceiling, fixture
LAMPS = {
    'bulb40': (430, 2550, 7.0, 0.55, 'lamp_bulb_bare'), 'bulb60': (680, 2650, 8.0, 0.55, 'lamp_bulb_bare'), 'pendant75': (900, 2700, 9.0, 0.9, 'lamp_pendant_enamel'), 'schoolhouse100': (1250, 2750, 11.0, 0.8, 'lamp_schoolhouse'),
    'globe150': (2000, 2800, 13.0, 0.7, 'lamp_schoolhouse'), 'chandelier': (3600, 2700, 14.0, 1.1, 'lamp_chandelier'), 'work200': (3000, 2800, 15.0, 0.8, 'lamp_warehouse'), 'fan60': (680, 2650, 8.0, 0.6, 'ceiling_fan_lamp'),
    'oil': (170, 1950, 5.0, None, 'lamp_oil'), 'table40': (330, 2500, 5.0, None, 'lamp_table'), 'floor60': (560, 2600, 6.0, None, 'lamp_floor'), 'red25': (160, 2000, 5.0, 0.7, 'lamp_pendant_red'), 'stage': (2400, 3000, 12.0, 0.4, 'lamp_stage'),
}
ROOM_LAMP = dict(shop='schoolhouse100', cafe='fan60', bar='pendant75', banking='globe150', public='globe150', lobby='chandelier', living='floor60', dining='pendant75', kitchen='bulb60', bed='table40', office='schoolhouse100', manager='table40',
                 garage='work200', warehouse='work200', work='work200', nave='schoolhouse100', court='globe150', waiting='globe150', ward='schoolhouse100', gym='work200', casino='pendant75', stage='stage', barn='oil', stable='oil',
                 cellar='bulb40', storage='bulb40', back='bulb40', store='bulb40', hall='bulb40', landing='bulb40', stair='bulb40', bath='bulb40', wc='bulb40', cell='bulb40', cellblock='bulb60', guard='pendant75', teller='pendant75', vault='bulb60',
                 press='work200', records='bulb60', armoury='bulb60', hidden='oil', tunnel='bulb40', dressing='bulb60', bunk='bulb60', booth='bulb40', floor='schoolhouse100', auditorium='schoolhouse100', surgery='globe150', library='table40')
# The darkest a room may be when somebody is in it: mean over all its surfaces, and straight from the lamps on the darkest wall (BC.Rooms.Light measures 4.0 of it in the game).
LUX, WALL_LUX = 14.0, 5.0
# Side walls in building space: yaw of something that stands with its back to the wall.
FACING = {'b': 0.0, 'l': 90.0, 'f': 180.0, 'r': 270.0}


class Furnisher:
    def __init__(self, plan, room, rnd, power=True, sag=0.0):
        self.plan, self.room, self.rnd, self.power, self.wear = plan, room, rnd, power, sag
        hd, hw = plan.d / 2, plan.w / 2

        def inset(v, edge):
            return 0.33 if abs(abs(v) - edge) < 0.01 else 0.08
        self.x0, self.y0 = room.x0 + inset(room.x0, hd), room.y0 + inset(room.y0, hw)
        self.x1, self.y1 = room.x1 - inset(room.x1, hd), room.y1 - inset(room.y1, hw)
        if room.x1 > hd - 0.01 and any(w['room'] == room.id and w['side'] == 'f' and w.get('kind') == 'shop' for w in plan.windows):
            # The floor of a show window reaches 70 cm into the shop.
            self.x1 = room.x1 - 0.74
        self.blocks, self.keeps, self.marks, self.lights, self.hung, self.entries = [], [], [], [], [], []
        self.items = room.items
        for d in plan.doors:
            if room.id not in (d['a'], d['b']):
                continue
            deep = 1.1 if d['kind'] not in ('garage', 'barn', 'dock') else 2.5
            u, half = (d['x'], d['w'] / 2 + 0.1) if d['axis'] == 'x' else (d['y'], d['w'] / 2 + 0.1)
            if d['axis'] == 'x':
                low = d['y'] < room.cy
                self.keeps.append((u - half, self.y0 if low else self.y1 - deep, u + half, self.y0 + deep if low else self.y1))
                self.entries.append((u, self.y0 + 0.35 if low else self.y1 - 0.35))
            else:
                low = d['x'] < room.cx
                self.keeps.append((self.x0 if low else self.x1 - deep, u - half, self.x0 + deep if low else self.x1, u + half))
                self.entries.append((self.x0 + 0.35 if low else self.x1 - 0.35, u))
        for l in plan.links:
            if l['kind'] == 'ladder' and room.id in (l['low'], l['high']):
                x0, y0, x1, y1 = l['rect']
                cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
                self.keeps.append((cx - 0.6, cy - 0.6, cx + 0.6, cy + 0.6))
                self.entries.append((cx, cy))
        self.wins = [w for w in plan.windows if w['room'] == room.id]

    # --- placing -------------------------------------------------------------------------------------------------------
    def _length(self, side):
        return (self.y0, self.y1) if side in 'fb' else (self.x0, self.x1)

    def _at(self, side, u, n):
        return {'b': (self.x0 + n, u), 'f': (self.x1 - n, u), 'l': (u, self.y0 + n), 'r': (u, self.y1 - n)}[side]

    def _free(self, box, pad=0.0, keeps=True):
        x0, y0, x1, y1 = box
        if x0 < self.x0 - 0.02 or y0 < self.y0 - 0.02 or x1 > self.x1 + 0.02 or y1 > self.y1 + 0.02:
            return False
        for b in self.blocks:
            if x0 < b[2] + pad and x1 > b[0] - pad and y0 < b[3] + pad and y1 > b[1] - pad:
                return False
        return not keeps or not any(x0 < b[2] and x1 > b[0] and y0 < b[3] and y1 > b[1] for b in self.keeps)

    def _box(self, x, y, w, d, yaw):
        if round(yaw / 90) % 2:
            w, d = d, w
        if abs(yaw / 90 - round(yaw / 90)) > 0.05:
            r = (abs(math.cos(math.radians(yaw))) * d + abs(math.sin(math.radians(yaw))) * w) / 2
            q = (abs(math.sin(math.radians(yaw))) * d + abs(math.cos(math.radians(yaw))) * w) / 2
            return (x - r, y - q, x + r, y + q)
        # yaw 0 faces +x: depth runs along x, width along y.
        return (x - d / 2, y - w / 2, x + d / 2, y + w / 2)

    def add(self, name, x, y, z, yaw, block=None, scale=1.0):
        item = dict(n=name, x=round(x, 3), y=round(y, 3), z=round(z, 3), r=round(yaw % 360, 1), s=scale)
        self.items.append(item)
        w, d, h, solid = ITEMS.get(name, (0.3, 0.3, 0.3, 0))
        if (solid if block is None else block):
            box = self._box(x, y, w, d, yaw)
            self.blocks.append((*box, h, item))
            item['b'] = 1
        return item

    def put(self, side, name, at=None, gap=0.04, front=0.55, z=0.0):
        """Against a wall. `at` 0..1 along it; the nearest free place is taken. `front` = depth left free for a person."""
        w, d, h, _ = ITEMS[name]
        lo, hi = self._length(side)
        lo, hi = lo + w / 2 + 0.02, hi - w / 2 - 0.02
        if hi < lo:
            return None
        want = lo + (hi - lo) * (self.rnd.random() if at is None else at)
        spans = [(q['y'] if q['axis'] == 'y' else q['x'], q['w']) for q in self.wins if q['side'] == side and z + h > q['z'] - self.room.z + 0.05]
        for i in range(120):
            u = want + (1 if i % 2 else -1) * ((i + 1) // 2) * 0.12
            if u < lo - 0.001 or u > hi + 0.001 or any(abs(u - v) < (w + q) / 2 for v, q in spans):
                continue
            x, y = self._at(side, u, gap + d / 2)
            box = self._box(x, y, w, d, FACING[side])
            if not self._free(box) or w > 0 and any(i['z'] < 0.1 and not i.get('b') and i['n'].startswith('chair') and box[0] - 0.24 < i['x'] < box[2] + 0.24 and box[1] - 0.24 < i['y'] < box[3] + 0.24 for i in self.items):
                continue
            if front:
                fx, fy = self._at(side, u, gap + d + front / 2)
                if not self._free(self._box(fx, fy, w * 0.7, front, FACING[side]), keeps=False):
                    continue
            item = self.add(name, x, y, z, FACING[side])
            item['side'], item['u'] = side, u
            return item
        return None

    def any(self, sides, name, **k):
        for s in sides:
            r = self.put(s, name, **k)
            if r:
                return r
        return None

    def mid(self, name, fx=0.5, fy=0.5, yaw=0.0, pad=0.35):
        """Free standing, at a fraction of the room (0 = back, left)."""
        w, d, _, _ = ITEMS[name]
        bx, by = self.x0 + (self.x1 - self.x0) * fx, self.y0 + (self.y1 - self.y0) * fy
        for ring in range(6):
            for i in range(8 if ring else 1):
                x, y = bx + math.cos(i * 0.785) * ring * 0.3, by + math.sin(i * 0.785) * ring * 0.3
                if self._free(self._box(x, y, w, d, yaw), pad):
                    return self.add(name, x, y, 0, yaw)
        return None

    def on(self, base, name, along=0.0, out=0.0, turn=0.0):
        if not base:
            return None
        a = math.radians(base['r'])
        x, y = base['x'] + math.cos(a) * out - math.sin(a) * along, base['y'] + math.sin(a) * out + math.cos(a) * along
        return self.add(name, x, y, base['z'] + ITEMS[base['n']][2], base['r'] + turn, block=0)

    def before(self, base, name, dist=0.0, along=0.0, turn=180.0):
        """In front of something and turned towards it, such as a chair at a desk."""
        if not base:
            return None
        d = ITEMS[base['n']][1] / 2 + ITEMS[name][1] / 2 + dist
        x, y = self.point(base, d, along)
        w, dd = ITEMS[name][0], ITEMS[name][1]
        if self._free(self._box(x, y, w, dd, base['r'] + turn), keeps=False):
            return self.add(name, x, y, 0, base['r'] + turn)
        return None

    def point(self, base, out, along=0.0):
        a = math.radians(base['r'])
        return base['x'] + math.cos(a) * out - math.sin(a) * along, base['y'] + math.sin(a) * out + math.cos(a) * along

    def swept(self, side, u, w):
        """Does a door in the wall round the corner open against this piece of wall?"""
        edge = {'f': self.room.x1, 'b': self.room.x0, 'l': self.room.y0, 'r': self.room.y1}[side]
        for d in self.plan.doors:
            if self.room.id in (d['a'], d['b']) and d['axis'] == ('x' if side in 'fb' else 'y'):
                across, along = (d['x'], d['y']) if side in 'fb' else (d['y'], d['x'])
                if abs(abs(across - edge) - d['w'] / 2) < 0.3 and abs(along - u) < d['w'] + w / 2 + 0.05:
                    return True
        return False

    def hang(self, side, name, z=1.4, at=None):
        w, _, h, _ = ITEMS[name]
        lo, hi = self._length(side)
        lo, hi = lo + w / 2 + 0.1, hi - w / 2 - 0.1
        if hi < lo:
            return None
        want = lo + (hi - lo) * (self.rnd.random() if at is None else at)
        spans = [(q['y'] if q['axis'] == 'y' else q['x'], q['w']) for q in self.wins if q['side'] == side]
        for d in self.plan.doors:
            if self.room.id in (d['a'], d['b']) and d['axis'] == ('y' if side in 'fb' else 'x'):
                edge = {'f': self.room.x1, 'b': self.room.x0, 'l': self.room.y0, 'r': self.room.y1}[side]
                if abs((d['x'] if side in 'fb' else d['y']) - edge) < 0.05:
                    spans.append((d['y'] if side in 'fb' else d['x'], d['w']))
        for b in self.blocks:
            if b[4] > z - 0.02 and b[5].get('side') == side:
                spans.append((b[5]['u'], ITEMS[b[5]['n']][0]))
        spans += [(u, q) for s, u, q, z0, z1 in self.hung if s == side and z0 < z + h and z1 > z]
        for i in range(80):
            u = want + (1 if i % 2 else -1) * ((i + 1) // 2) * 0.15
            if lo <= u <= hi and not any(abs(u - v) < (w + q) / 2 + 0.05 for v, q in spans):
                x, y = self._at(side, u, 0.01)
                if self.swept(side, u, w):
                    continue
                self.hung.append((side, u, w, z, z + h))
                return self.add(name, x, y, z, FACING[side], block=0)
        return None

    # --- markers and light ---------------------------------------------------------------------------------------------
    def mark(self, kind, base=None, out=0.45, along=0.0, turn=180.0, x=None, y=None, z=0.0, yaw=0.0, **data):
        if base:
            x, y = self.point(base, (ITEMS[base['n']][1] / 2 if out >= 0 else -ITEMS[base['n']][1] / 2) + out, along)
            yaw = base['r'] + turn
        elif x is None:
            return None
        if base:
            data.setdefault('of', id(base))
        m = dict(t=kind, room=self.room.id, x=round(x, 3), y=round(y, 3), z=round(z, 3), r=round(yaw % 360, 1), **data)
        self.marks.append(m)
        return m

    def seat(self, base, z=0.45, **k):
        """A place to sit: the seat itself and the way it faces."""
        return base and self.mark('seat', x=base['x'], y=base['y'], z=z, yaw=base['r'], of=id(base), **k)

    def chairs(self, table, n, chair='chair_wood', kind='seat', **data):
        if not table:
            return
        w, d = ITEMS[table['n']][0], ITEMS[table['n']][1]
        for i in range(n):
            a = i * 360.0 / n if n != 2 else (0, 180)[i]
            r = math.radians(a + table['r'])
            reach = (d if round(a / 90) % 2 == 0 else w) / 2 + 0.12
            x, y = table['x'] + math.cos(r) * reach, table['y'] + math.sin(r) * reach
            if self.x0 + 0.2 < x < self.x1 - 0.2 and self.y0 + 0.2 < y < self.y1 - 0.2:
                c = self.add(chair, x, y, 0, math.degrees(r) + 180 + self.rnd.uniform(-9, 9), block=0)
                c['at'] = id(table)
                self.mark(kind, x=x, y=y, z=0.45, yaw=c['r'], of=id(c), **data)

    def lamp(self, name, x=None, y=None, z=None, on=None):
        if not self.power and name not in ('oil',):
            name = 'oil'
        lumens, kelvin, reach, drop, fixture = LAMPS[name]
        if drop is None:
            base = on or (None if self.room.kind in ('stair', 'ladder', 'hall', 'landing', 'closet', 'wc') else self.any('lbrf', 'side_table'))
            if base is None:
                return self.hanging()
            floor = name == 'floor60'
            item = self.any('fblr', 'lamp_floor') if floor else self.on(base, fixture)
            if item is None:
                return self.lamp('bulb60')
            self.lights.append(dict(x=item['x'], y=item['y'], z=round(1.45 if floor else item['z'] + 0.33, 3), lm=lumens, k=kelvin, r=reach, f=None, room=self.room.id, of=id(item if floor else base)))
            return None
        x = self.room.cx if x is None else x
        y = self.room.cy if y is None else y
        self.lights.append(dict(x=round(x, 3), y=round(y, 3), z=round(self.room.h - drop, 3), lm=lumens, k=kelvin, r=reach, f=fixture, room=self.room.id, top=self.room.h))
        return None

    def hanging(self):
        if self.power:
            return self.lamp('bulb60')
        self.lights.append(dict(x=round(self.room.cx, 3), y=round(self.room.cy, 3), z=round(self.room.h - 0.75, 3), lm=170, k=1950, r=5.0, f='lamp_oil_hanging', room=self.room.id, top=self.room.h))
        return None

    def lamps(self, name):
        """One fixture for about every 28 square metres, evenly spread."""
        if LAMPS[name][3] is None:
            return self.lamp(name)
        w, d = self.y1 - self.y0, self.x1 - self.x0
        size = 8.5 if name in ('work200', 'globe150', 'chandelier') else 5.5
        nx, ny = max(1, round(d / size)), max(1, round(w / size))
        for i in range(nx):
            for j in range(ny):
                before = len(self.lights)
                self.lamp(name, self.x0 + d * (i + 0.5) / nx, self.y0 + w * (j + 0.5) / ny)
                if nx * ny > 1:
                    # Old bulbs are black inside, new ones bright, and one in nine is dead: a room of equal lamps looks like an office of today. From the place, not from
                    # self.rnd, or every chair after it would stand elsewhere.
                    for l in self.lights[before:]:
                        age = abs(math.sin(l['x'] * 12.9898 + l['y'] * 78.233 + self.room.h * 3.7) * 43758.5453) % 1.0
                        l['lm'] = round(l['lm'] * (0.04 if age < 0.11 and nx * ny > 3 else 0.55 + 0.55 * age))
                        l['k'] = round(l['k'] - 160 * (1 - age))

    def bright(self):
        """No room darker than LUX on average over its walls, floor and ceiling, and the light of its lamps reaches every corner. A lamp of paraffin with a mantle gives as much as a bulb of 60 watts."""
        w, d, h = self.room.w, self.room.d, self.room.h
        # Pale walls send four tenths of the light back.
        need = LUX * 2 * (w * d + w * h + d * h) * 0.6
        have = sum(l['lm'] for l in self.lights)
        # The darkest wall gets light straight from a lamp.
        ends = [(self.x0 + 0.3, (self.y0 + self.y1) / 2), (self.x1 - 0.3, (self.y0 + self.y1) / 2), ((self.x0 + self.x1) / 2, self.y0 + 0.3), ((self.x0 + self.x1) / 2, self.y1 - 0.3)]
        for l in self.lights:
            far = max(math.hypot(x - l['x'], y - l['y'], h) for x in (self.x0, self.x1) for y in (self.y0, self.y1))
            l['r'] = round(max(l['r'], far * (1.25 if len(self.lights) == 1 else 0.8)), 1)
        least = min(sum(l['lm'] / (4 * math.pi) / max(0.25, (x - l['x']) ** 2 + (y - l['y']) ** 2 + (1.5 - l['z']) ** 2) for l in self.lights) for x, y in ends)
        more = max(1.0, need / have, WALL_LUX / least)
        for l in self.lights if more > 1 else ():
            l['lm'] = round(l['lm'] * more)

    # --- walk test -----------------------------------------------------------------------------------------------------
    def walkable(self):
        """Grid of free floor for somebody 0.48 m wide: (cells, nx, ny). 1 = free."""
        cell, body = self.CELL, 0.24
        nx, ny = max(1, int((self.x1 - self.x0) / cell)), max(1, int((self.y1 - self.y0) / cell))
        grid = bytearray(b'\x01') * (nx * ny)
        for x0, y0, x1, y1, h, _ in self.blocks:
            if h < 0.3:
                continue
            # Cell centres inside the grown box.
            i0, i1 = max(0, math.ceil((x0 - body - self.x0) / cell - 0.5)), min(nx - 1, math.floor((x1 + body - self.x0) / cell - 0.5))
            j0, j1 = max(0, math.ceil((y0 - body - self.y0) / cell - 0.5)), min(ny - 1, math.floor((y1 + body - self.y0) / cell - 0.5))
            if j1 >= j0:
                blank = bytes(j1 - j0 + 1)
                for i in range(i0, i1 + 1):
                    grid[i * ny + j0:i * ny + j1 + 1] = blank
        return grid, nx, ny

    CELL = 0.25
    BED = 1.35      # how near one must come to a bed

    def _near(self, grid, nx, ny, x, y, reach):
        """The free cell closest to a point, or None."""
        cell, best = self.CELL, None
        fi, fj = (x - self.x0) / cell - 0.5, (y - self.y0) / cell - 0.5
        span = reach / cell
        for i in range(max(0, math.ceil(fi - span)), min(nx, math.floor(fi + span) + 1)):
            for j in range(max(0, math.ceil(fj - span)), min(ny, math.floor(fj + span) + 1)):
                if grid[i * ny + j]:
                    d = (i - fi) ** 2 + (j - fj) ** 2
                    if d <= span * span and (best is None or d < best[0]):
                        best = (d, i * ny + j)
        return best and best[1]

    LONG = {'seat', 'bed', 'register', 'safe', 'stash', 'cover', 'phone', 'loot'}

    def flaws(self):
        """What cannot be reached: list of ('door', i) and ('mark', i)."""
        if not self.entries:
            return []
        grid, nx, ny = self.walkable()
        begin = self._near(grid, nx, ny, *self.entries[0], 0.5)
        if begin is None:
            return [('door', 0)]
        # 2 = reached
        grid[begin], stack = 2, [begin]
        while stack:
            c = stack.pop()
            j = c % ny
            for n in (c + ny, c - ny, c + 1 if j < ny - 1 else -1, c - 1 if j else -1):
                if 0 <= n < nx * ny and grid[n] == 1:
                    grid[n] = 2
                    stack.append(n)
        reached = grid.translate(bytes([0, 0, 1]) + bytes(253))
        out = [('door', n) for n, e in enumerate(self.entries) if self._near(reached, nx, ny, *e, 0.5) is None]
        return out + [('mark', n) for n, m in enumerate(self.marks) if not m.get('outside') and self._near(reached, nx, ny, m['x'], m['y'], self.BED if m['t'] == 'bed' else 0.95 if m['t'] in self.LONG else 0.5) is None]

    def settle(self):
        """Takes out furniture until the room can be walked. Returns what had to go."""
        gone = []
        for _ in range(60):
            bad = self.flaws()
            if not bad:
                return gone
            loose = [b for b in self.blocks if not b[5].get('fixed')]
            if not any(k == 'door' for k, _ in bad):
                # Markers nobody can reach go when there is another of their kind; only a unique one is worth making room for.
                drop = set()
                left = {}
                for m in self.marks:
                    left[m['t']] = left.get(m['t'], 0) + 1
                for _, n in bad:
                    kind = self.marks[n]['t']
                    if kind in ('seat', 'cover', 'work', 'stand') or left[kind] > 1 or not loose:
                        drop.add(n)
                        left[kind] -= 1
                if drop:
                    self.marks = [m for n, m in enumerate(self.marks) if n not in drop]
                    continue
            if not loose:
                return gone
            victim = loose[-1]
            self.blocks.remove(victim)
            item = victim[5]
            self.items[:] = [i for i in self.items if i is not item and not (math.hypot(i['x'] - item['x'], i['y'] - item['y']) < 0.9 and i['z'] > 0.3 and item['z'] == 0 and i.get('b') is None and not i.get('side') and i['z'] < 1.3)]
            self.marks = [m for m in self.marks if m.get('of') != id(item)]
            if any(l.get('of') == id(item) for l in self.lights):
                self.lights = [l for l in self.lights if l.get('of') != id(item)]
                if not self.lights:
                    self.hanging()
            gone.append(item['n'])
        return gone

    def cover(self):
        """Waist-high and taller furniture people can crouch behind."""
        n = 0
        for x0, y0, x1, y1, h, item in self.blocks:
            if h < 0.75 or max(x1 - x0, y1 - y0) < 0.9 or n >= 6 or item['n'] in ('stall', 'screen_folding', 'theatre_seats', 'boxing_ring'):
                continue
            a = math.radians(item['r'])
            depth = ITEMS[item['n']][1]
            for s in (1, -1):
                x, y = item['x'] + math.cos(a) * s * (depth / 2 + 0.4), item['y'] + math.sin(a) * s * (depth / 2 + 0.4)
                if self._free((x - 0.2, y - 0.2, x + 0.2, y + 0.2), keeps=False):
                    self.mark('cover', x=x, y=y, yaw=item['r'] + (180 if s > 0 else 0), high=int(h > 1.4))
                    n += 1
                    break


# --- rooms -------------------------------------------------------------------------------------------------------------------
def counter_line(f, side, pieces, lane=0.95, back='shelf_goods', register=True, first=0.5, role='clerk'):
    """A run of counters along a wall with a lane for the clerk and shelves behind. Entry to the lane is at its ends."""
    lo, hi = f._length(side)
    w = ITEMS[pieces[0]][0]
    room = hi - lo - 1.0
    while pieces and sum(ITEMS[p][0] for p in pieces) > room:
        pieces = pieces[:-1]
    if back:
        n = max(1, int((hi - lo) // (ITEMS[back][0] + 0.15)))
        for i in range(n):
            f.put(side, back, at=(i + 0.5) / n, front=0)
    if not pieces:
        return []
    total = sum(ITEMS[p][0] for p in pieces)
    depth = (ITEMS[back][1] if back else 0) + lane
    u = lo + (hi - lo - total) * first
    out = []
    for p in pieces:
        w, d, _, _ = ITEMS[p]
        x, y = f._at(side, u + w / 2, depth + d / 2)
        if f._free(f._box(x, y, w, d, FACING[side])):
            item = f.add(p, x, y, 0, FACING[side])
            item['fixed'] = 1
            out.append(item)
        u += w
    if out:
        # The till stands on a counter with a top, not on a show case.
        main = next((c for c in out if c['n'] in ('counter_shop', 'bar_counter', 'counter_lunch')), out[len(out) // 2])
        f.mark('counter', main, out=0.45)
        f.mark('work', main, out=-0.45, turn=0.0, role=role)
        if register:
            r = f.on(main, 'cash_register')
            f.mark('register', main, out=-0.4, turn=0.0, item=register if isinstance(register, str) else 'till')
    return out


def desk(f, side, name='desk_plain', phone=False, role='office', at=None):
    """A desk facing into the room, its owner between it and the wall."""
    w, d, _, _ = ITEMS[name]
    lo, hi = f._length(side)
    want = f.rnd.random() if at is None else at
    for i in range(24):
        u = lo + w / 2 + (hi - lo - w) * min(1, max(0, want + (1 if i % 2 else -1) * ((i + 1) // 2) * 0.08))
        x, y = f._at(side, u, 0.95 + d / 2)
        if hi - lo > w and f._free(f._box(x, y, w, d, FACING[side])) and f._free(f._box(*f._at(side, u, 0.5), 0.6, 0.7, FACING[side]), keeps=False):
            t = f.add(name, x, y, 0, FACING[side])
            cx, cy = f.point(t, -d / 2 - 0.32)
            f.add('chair_office', cx, cy, 0, FACING[side], block=0)
            f.mark('seat', x=cx, y=cy, z=0.47, yaw=FACING[side], role=role)
            if phone:
                # Lamp, telephone, blotter and papers in one.
                f.on(t, 'clutter_papers')
                f.mark('phone', t, out=-0.3, along=-0.35, turn=0.0)
            elif f.rnd.random() < 0.6:
                f.on(t, 'typewriter', 0.0, -0.05)
            else:
                f.on(t, 'clutter_papers')
            return t
    return None


def r_shop(f):
    theme = f.room.label if f.room.label != 'shop' else 'grocery'
    side, far = ('l', 'r') if f.rnd.random() < 0.5 else ('r', 'l')
    narrow = f.y1 - f.y0 < 3.6
    sets = dict(
        grocery=(['counter_shop', 'counter_glass', 'counter_shop'], 'shelf_goods', ['shelf_goods', 'barrel_goods', 'icebox_soda'], ['table_display', 'sack_stack']),
        general=(['counter_shop', 'counter_glass', 'counter_shop'], 'shelf_goods', ['shelf_dry', 'shelf_tools', 'stove_pot'], ['barrel_goods', 'table_display', 'sack_stack', 'barrel_goods']),
        hardware=(['counter_shop', 'counter_glass', 'counter_shop'], 'shelf_tools', ['shelf_tools', 'shelf_tools'], ['table_display', 'barrel_goods', 'barrel_goods']),
        guns=(['counter_shop', 'counter_glass', 'counter_glass'], 'gun_rack', ['shelf_tools', 'gun_rack', 'shelf_tools'], ['table_display', 'barrel_goods']),
        feed=(['counter_shop', 'counter_shop'], 'shelf_goods', ['sack_stack', 'feed_bin', 'shelf_tools'], ['sack_stack', 'sack_stack', 'barrel_goods']),
        drugs=(['counter_shop', 'counter_glass', 'counter_lunch'], 'shelf_drugs', ['shelf_drugs', 'medicine_cabinet'], ['table_round', 'table_display']),
        dry=(['counter_shop', 'counter_shop', 'counter_glass'], 'shelf_dry', ['shelf_dry', 'shelf_shoes', 'mirror_tall'], ['table_display', 'rack_clothes', 'dress_form']),
        tailor=(['counter_shop', 'counter_shop'], 'shelf_dry', ['mirror_tall', 'rack_clothes', 'rack_clothes'], ['dress_form', 'table_display', 'dress_form']),
        shoes=(['counter_shop'], 'shelf_shoes', ['shelf_shoes', 'bench_wood', 'shelf_shoes'], ['bench_wood']),
        jeweler=(['counter_shop', 'counter_glass', 'counter_glass'], 'shelf_dry', ['mirror_tall', 'counter_glass', 'workbench'], ['table_display']),
        pawn=(['counter_shop', 'counter_glass', 'counter_glass'], 'shelf_goods', ['gun_rack', 'shelf_dry', 'trunk', 'phonograph_shelf'], ['table_display', 'crate']),
        butcher=(['counter_shop', 'meat_case', 'meat_case'], 'shelf_goods', ['icebox', 'icebox'], ['barrel_goods']),
        bakery=(['counter_shop', 'counter_glass'], 'shelf_goods', ['shelf_goods', 'bench_wood'], ['table_round']),
        radio=(['counter_shop'], 'shelf_dry', ['radio_cabinet', 'radio_cabinet', 'jukebox_phonograph', 'radio_cabinet'], ['radio_cabinet', 'table_display']),
        laundry=(['counter_shop'], 'shelf_dry', ['washing_machine', 'washing_machine', 'rack_clothes'], ['ironing_table', 'ironing_table']),
        parts=(['counter_shop', 'counter_shop'], 'shelf_tools', ['tyre_stack', 'shelf_tools', 'oil_drum'], ['tyre_stack']),
        undertaker=(['desk_plain'], None, ['coffin', 'coffin', 'bench_wood'], ['coffin']),
    ).get(theme, None) or (['counter_shop', 'counter_shop'], 'shelf_goods', ['shelf_dry', 'shelf_goods'], ['table_display'])
    counters, back, wall, floor = sets
    n = 1 if f.x1 - f.x0 < 4.6 else 2 if f.x1 - f.x0 < 7 else 3
    if narrow or f.y1 - f.y0 < 4.3:
        made = counter_line(f, 'b' if not any(d['axis'] == 'y' and abs(d['x'] - f.room.x0) < 0.05 and f.room.id in (d['a'], d['b']) for d in f.plan.doors) else side, counters[:1], lane=0.85, back=None)
    else:
        made = counter_line(f, side, counters[:n], back=back, first=0.35)
    if not made:
        t = f.any(side + far + 'b', 'counter_shop', gap=0.9, front=0.8)
        if t:
            t['fixed'] = 1
            f.on(t, 'cash_register')
            f.mark('counter', t)
            f.mark('register', t, out=-0.4, turn=0.0, item='till')
            f.mark('work', t, out=-0.45, turn=0.0, role='clerk')
    elif len(made) > 1:
        shelf = next((c for c in made if c['n'] == 'counter_shop' and not any(abs(i['x'] - c['x']) + abs(i['y'] - c['y']) < 0.3 and i['n'] == 'cash_register' for i in f.items)), None)
        f.on(shelf, f.rnd.choice(['scale_counter', 'coffee_grinder', 'candy_jars']))
    for name in wall:
        if name in ITEMS:
            f.put(far, name)
    for i, name in enumerate(floor[:max(1, int((f.x1 - f.x0) * (f.y1 - f.y0) / 14))]):
        t = f.mid(name, 0.3 + 0.5 * ((i * 0.37) % 1), 0.55, 90.0)
    f.hang(far, 'clock_wall', 2.0)
    f.hang(far, 'calendar_wall', 1.5)
    if theme in ('drugs', 'general', 'grocery', 'hardware'):
        t = f.hang(side if narrow else 'b', 'telephone_wall', 1.25)
        if t:
            f.mark('phone', x=t['x'], y=t['y'], yaw=t['r'] + 180)
    f.mark('stand', x=f.room.cx, y=f.room.cy, role='customer')


def r_barber(f):
    for i in range(max(1, min(4, int((f.x1 - f.x0 - 1.4) / 1.7)))):
        s = f.put('l', 'barber_station', at=(i + 0.5) / max(1, min(4, int((f.x1 - f.x0 - 1.4) / 1.7))), front=0)
        if s:
            c = f.before(s, 'barber_chair', 0.45, turn=180)
            if c:
                f.seat(c, 0.55, role='barber')
                f.mark('work', c, out=0.1, along=0.75, role='barber')
    for i in range(3):
        b = f.put('r', 'bench_wood' if i % 2 == 0 else 'chair_wood')
        f.seat(b)
    t = f.put('b', 'counter_shop')
    if t:
        f.on(t, 'cash_register')
        f.mark('counter', t)
        f.mark('register', t, item='till')
    f.hang('r', 'clock_wall', 2.0)
    f.hang('b', 'mirror_wall', 1.4)


def r_cafe(f):
    side, far = ('l', 'r') if f.rnd.random() < 0.5 else ('r', 'l')
    n = max(1, min(3, int((f.x1 - f.x0 - 2.0) / 2.5)))
    made = counter_line(f, side, ['counter_lunch'] * n, back='back_bar', first=0.2, role='waitress')
    for c in made:
        for a in (-0.8, 0.0, 0.8):
            s = f.before(c, 'bar_stool', 0.12, a)
            f.seat(s, 0.75)
    if made:
        f.on(made[0], 'coffee_urn', 0.6, -0.1)
        f.on(made[-1], 'pie_case', -0.7, 0.05)
    k = max(1, int((f.x1 - f.x0 - 1.0) / 2.05))
    for i in range(k):
        b = f.put(far, 'booth', at=(i + 0.5) / k, front=0.4)
        if b:
            f.on(b, 'clutter_bottles')['z'] = 0.76
            for along in (-0.68, 0.68):
                sx, sy = f.point(b, 0.0, along)
                f.mark('seat', x=sx, y=sy, z=0.46, yaw=b['r'] + (90 if along < 0 else -90), role='patron', of=id(b))
    for i in range(3):
        t = f.mid('table_square', 0.25 + 0.27 * i, 0.55, 0)
        f.chairs(t, 2 + 2 * (i % 2), role='patron')
        if t:
            f.on(t, 'clutter_plates')
    j = f.put('f', 'jukebox_phonograph') or f.put('b', 'jukebox_phonograph')
    if j:
        f.mark('radio', j)
    f.hang('b', 'clock_wall', 2.0)
    p = f.hang('b', 'telephone_wall', 1.25)
    if p:
        f.mark('phone', x=p['x'], y=p['y'], yaw=p['r'] + 180)


def r_bar(f):
    side, far = ('l', 'r') if f.rnd.random() < 0.5 else ('r', 'l')
    n = max(1, min(3, int((f.x1 - f.x0 - 2.0) / 2.5)))
    made = counter_line(f, side, ['bar_counter'] * n, back='back_bar', first=0.4, role='bartender')
    for c in made:
        for a in (-0.75, 0.15):
            f.seat(f.before(c, 'bar_stool', 0.12, a), 0.75, role='patron')
        f.on(c, 'clutter_bottles', 0.6)
        f.before(c, 'spittoon', 0.25, 1.1)
    i = 0
    for fx in (0.15, 0.4, 0.65, 0.88):
        for fy in ((0.55, 0.82) if far == 'r' else (0.18, 0.45)):
            t = f.mid('table_round', fx, fy, 0)
            if t:
                f.chairs(t, 3 + i % 2, role='patron')
                f.on(t, 'clutter_bottles')
                i += 1
            if i > (f.x1 - f.x0) * (f.y1 - f.y0) / 11:
                break
    p = f.any(far + 'bf', 'piano_upright')
    if p:
        c = f.before(p, 'bar_stool', 0.05)
        f.seat(c, 0.5, role='pianist')
        f.mark('piano', p)


def r_banking(f):
    """Teller cages stand in the room behind the public space; this is the public side."""
    for i in range(2):
        t = f.mid('writing_stand', 0.5, 0.3 + 0.4 * i, 0)
        if t:
            f.mark('stand', t, role='customer')
    for s in 'lr':
        f.seat(f.put(s, 'bench_wood'), role='customer')
    f.put('f', 'flag_stand')
    f.hang('l', 'clock_wall', 2.6)
    # The wall towards the offices is twelve metres long and was bare. Nothing below the reach of a hand but the calendar and the notices.
    for q in f.plan.rooms:
        if q.kind == 'teller' and q.level == f.room.level:
            # Open above the panelling: nothing can hang there.
            f.hung.append(('b', (q.y0 + q.y1) / 2, q.y1 - q.y0, 0.0, 4.0))
    for at, name, z in ((0.05, 'picture_frame', 1.75), (0.14, 'calendar_wall', 1.5), (0.23, 'picture_frame', 1.75), (0.86, 'map_wall', 1.45), (0.96, 'picture_frame', 1.75)):
        f.hang('b', name, z, at)
    for s, at in (('l', 0.25), ('r', 0.25), ('r', 0.8)):
        f.hang(s, 'picture_frame', 1.75, at)
    f.put('b', 'bench_wood', at=0.08)
    for s in 'lr':
        f.put(s, 'spittoon')
    f.mark('guard', x=f.x1 - 0.8, y=f.y0 + 0.8, yaw=225, role='guard')
    f.mark('hostage', x=f.room.cx, y=f.y0 + 1.0, yaw=0)
    f.mark('hostage', x=f.room.cx, y=f.y1 - 1.0, yaw=0)


def r_teller(f):
    lo, hi = f._length('f')
    n = max(1, int((hi - lo - 0.9) / 1.5))
    start = lo + 0.05
    for i in range(n):
        x, y = f._at('f', start + 0.75 + i * 1.5, 0.42)
        if f._free(f._box(x, y, 1.5, 0.8, 0.0)):
            t = f.add('teller_cage', x, y, 0, 0.0)
            t['fixed'] = 1
            f.mark('counter', x=f.room.x1 + 0.6, y=y, yaw=180, outside=1)
            f.mark('register', t, out=-0.35, turn=0.0, item='drawer')
            f.mark('work', t, out=-0.5, turn=0.0, role='teller')
    f.put('b', 'desk_plain')
    f.put('b', 'filing_cabinet')
    f.put('b', 'filing_cabinet')
    f.hang('b', 'clock_wall', 2.0)
    f.mark('alarm', x=f.x0 + 0.5, y=f.room.cy, yaw=180)


def r_vault(f):
    for i in range(2):
        b = f.put('l' if i else 'r', 'deposit_boxes')
        if b:
            f.mark('loot', b, item='boxes')
    s = f.any('blr', 'safe')
    if s:
        s['fixed'] = 1
        f.mark('safe', s, item='vault')
    t = f.any('lrb', 'table_square', front=0.4)
    if t:
        f.mark('loot', t, item='cash')


def r_office(f):
    boss = f.room.kind == 'manager'
    d = desk(f, 'b', 'desk_banker' if boss else 'desk_plain', phone=True, role='manager' if boss else 'office', at=0.5) or desk(f, 'l', 'desk_plain', phone=True) or f.any('brl', 'desk_plain')
    if d and boss:
        for a in (-0.4, 0.4):
            f.seat(f.before(d, 'chair_wood', 0.3, a), role='visitor')
    for s in ('l', 'r', 'l'):
        f.put(s, 'filing_cabinet')
    f.any('rl', 'bookcase')
    if boss or f.rnd.random() < 0.35:
        s = f.any('lrbf', 'safe_small')
        if s:
            f.mark('safe', s, item='office')
    f.any('frl', 'coat_stand')
    f.hang('l', 'map_wall' if f.rnd.random() < 0.4 else 'picture_frame', 1.4)
    f.hang('r', 'clock_wall', 2.0)
    if boss and not any(m['t'] == 'phone' for m in f.marks):
        p = f.hang('r', 'telephone_wall', 1.25) or f.hang('l', 'telephone_wall', 1.25)
        if p:
            f.mark('phone', x=p['x'], y=p['y'], yaw=p['r'] + 180)
    if not any(m['t'] == 'seat' for m in f.marks):
        f.mark('stand', x=f.room.cx, y=f.room.cy, role='office')


def r_living(f):
    warm = f.any('lrb', 'fireplace') if f.power and f.room.h > 2.6 and f.rnd.random() < 0.5 else f.any('lrb', 'stove_pot')
    if warm:
        f.mark('stove', warm)
    f.mid('rug', 0.5, 0.5, 0, 0)
    s = f.any('rlfb', 'sofa')
    f.seat(s)
    f.seat(f.any('lrfb', 'armchair'))
    if f.rnd.random() < 0.6:
        f.seat(f.any('flrb', 'rocking_chair'))
    if f.power:
        r = f.any('blrf', 'radio_cabinet')
        if r:
            f.mark('radio', r)
    b = f.any('bflr', 'bookshelf_low')
    if b:
        f.mark('stash', b, item='shelf')
    for s in 'lrbf':
        f.hang(s, 'picture_frame', 1.5)


def r_dining(f):
    t = f.mid('table_dining', 0.5, 0.5, 90.0 if f.y1 - f.y0 < f.x1 - f.x0 else 0.0)
    f.chairs(t, 4)
    if t:
        f.on(t, 'clutter_plates')
    f.any('lrb', 'cupboard')
    f.hang('b', 'picture_frame', 1.5)


def r_kitchen(f):
    big = f.room.label in ('restaurant', 'hotel')
    s = f.any('blr', 'stove_kitchen')
    if s:
        f.mark('stove', s, role='cook')
        if big:
            f.any('blr', 'stove_kitchen')
    k = f.any('lrbf', 'sink_kitchen')
    if k:
        f.mark('work', k, role='cook')
    f.any('rlb', 'icebox')
    c = f.any('lrfb', 'cupboard')
    if c:
        f.mark('stash', c, item='flour_tin')
    t = f.mid('table_kitchen', 0.5, 0.5, 0)
    if t:
        f.on(t, 'clutter_kitchen')
        if not big:
            f.chairs(t, f.rnd.choice([2, 4]))
    f.hang('l', 'shelf_wall', 1.5)
    f.hang('f', 'calendar_wall', 1.5)


def r_bed(f):
    poor = not f.power or f.wear > 0.6
    b = f.any('brlf', 'bed_double' if not poor or f.rnd.random() < 0.5 else 'bed_single', at=0.5 if f.y1 - f.y0 > 3.2 else 0.05)
    b = b or f.any('blrf', 'bed_single', front=0.3) or f.any('blrf', 'cot', front=0.2)
    if b:
        f.mark('bed', x=b['x'], y=b['y'], z=0.55, yaw=b['r'])
        n = f.put(b['side'], 'nightstand', at=0.9, front=0)
        if n:
            f.lamp('table40', on=n)
    w = f.any('lrfb', 'wardrobe' if not poor else 'trunk')
    if w:
        f.mark('stash', w, item='clothes')
        f.mark('wardrobe', w)
    f.any('rlfb', 'dresser' if not poor else 'washstand')
    if not poor:
        f.any('flrb', 'chair_wood', front=0)
    f.hang('l', 'mirror_wall', 1.4)
    f.hang('r', 'picture_frame', 1.5)


def r_bath(f):
    f.any('blrf', 'toilet')
    s = f.any('lrfb', 'sink_bath')
    if s:
        f.mark('wash', s)
        f.hang(s['side'], 'mirror_wall', 1.4, 0.5)
    if f.room.kind == 'bath':
        f.any('rlbf', 'bathtub', front=0.4)


def r_store(f):
    for i, s in enumerate('lrlrb'):
        t = f.put(s, 'shelf_storage' if i % 2 == 0 else 'crate_stack')
        if t and i == 0:
            f.mark('stash', t, item='stock')
    for n in ('barrel', 'crate', 'sack_stack', 'crate'):
        f.any('blr', n)
    if (f.x1 - f.x0) * (f.y1 - f.y0) > 30:
        for i in range(3):
            f.mid('crate_stack', 0.25 + 0.25 * i, 0.5, 0, 0.8)
    f.mark('work', x=f.room.cx, y=f.room.cy, role='stock')


def r_cellar(f):
    f.any('blr', 'furnace' if f.power else 'coal_heap')
    if f.power:
        f.any('lrb', 'coal_heap')
    for n in ('shelf_storage', 'barrel', 'crate_stack', 'barrel', 'trunk'):
        t = f.any('lrbf', n)
        if t and n in ('shelf_storage', 'trunk'):
            f.mark('stash', t, item='cellar')
    f.mark('hide', x=f.x0 + 0.6, y=f.y1 - 0.6, yaw=0)


def r_still(f):
    s = f.mid('still_pot', 0.4, 0.5, 0)
    if s:
        f.mark('work', s, role='moonshiner')
    for n in ('mash_barrels', 'mash_barrels', 'crate_stack', 'shelf_bottles'):
        t = f.any('lrb', n)
        if t and n == 'crate_stack':
            f.mark('loot', t, item='whisky')


def r_warehouse(f):
    nx = max(1, int((f.x1 - f.x0) / 4.5))
    ny = max(1, int((f.y1 - f.y0) / 4.0))
    goods = {'cotton': ['cotton_bale'], 'whisky': ['crate_stack', 'barrel'], 'gin': ['gin_stand', 'cotton_bale'], 'saw': ['saw_table', 'crate_stack'], 'cement': ['sack_stack', 'barrel']}.get(f.room.label, ['crate_stack', 'crate_stack', 'barrel', 'cotton_bale', 'sack_stack'])
    n = 0
    for i in range(nx):
        for j in range(ny):
            if f.rnd.random() < 0.75:
                t = f.mid(f.rnd.choice(goods), (i + 0.5) / nx, (j + 0.5) / ny, f.rnd.choice([0, 90]), 0.7)
                if t:
                    n += 1
                    if n == 2:
                        f.mark('loot', t, item='freight')
    for s in 'lrb':
        f.put(s, 'shelf_storage')
        f.put(s, 'crate_stack')
    f.any('lr', 'hand_truck')
    f.mark('work', x=f.room.cx, y=f.room.cy, role='loader')


def r_garage(f):
    for s, n in (('l', 'workbench'), ('r', 'shelf_tools'), ('r', 'tyre_stack'), ('l', 'oil_drum'), ('r', 'oil_drum'), ('b', 'workbench'), ('l', 'tyre_stack')):
        t = f.put(s, n)
        if t and n == 'workbench':
            f.mark('work', t, role='mechanic')
            f.hang(t['side'], 'tool_board', 1.45)
    if (f.x1 - f.x0) * (f.y1 - f.y0) > 60:
        f.mid('engine_hoist', 0.3, 0.3, 0, 0.6)
    f.mark('car', x=f.room.cx, y=f.room.cy, yaw=0)


def r_nave(f):
    p = f.put('b', 'pulpit', at=0.5, gap=0.9, front=0.6)
    if p:
        p['fixed'] = 1
        f.mark('work', p, out=-0.45, turn=0.0, role='preacher')
    f.put('b', 'piano_upright', at=0.95)
    lanes = ((0.25, 0.75) if f.y1 - f.y0 > 6.2 else (0.36,) if f.y1 - f.y0 > 4 else (0.5,))
    rows = int((f.x1 - f.x0 - 4.2) / 1.15)
    for i in range(rows):
        for fy in lanes:
            x, y = f.x0 + 3.0 + i * 1.15, f.y0 + (f.y1 - f.y0) * fy
            if f._free(f._box(x, y, 2.4, 0.9, 180)):
                f.add('pew', x, y, 0, 180)
                f.mark('seat', x=x, y=y - 0.6, z=0.45, yaw=180, role='worshipper')
                f.mark('seat', x=x, y=y + 0.6, z=0.45, yaw=180, role='worshipper')
    f.any('lr', 'stove_pot')


def r_court(f):
    j = f.put('b', 'judge_bench', at=0.5, gap=0.8, front=0.8)
    if j:
        j['fixed'] = 1
        f.mark('seat', x=j['x'] - 0.75, y=j['y'], z=0.6, yaw=0, role='judge')
    f.put('b', 'witness_stand', at=0.12)
    f.put('l', 'jury_box', at=0.4)
    for y in (0.35, 0.68):
        t = f.mid('desk_plain', 0.5, y, 180)
        f.seat(f.before(t, 'chair_wood', 0.05, turn=180) if t else None, role='lawyer')
    for i in range(3):
        for fy in (0.25, 0.75):
            p = f.mid('pew', 0.7 + i * 0.13, fy, 180, 0.2)
            f.seat(p, role='public')
    f.put('b', 'flag_stand')


def r_waiting(f):
    n = max(1, int((f.y1 - f.y0) / 3.6))
    for i in range(n):
        for fx in (0.35, 0.7):
            b = f.mid('waiting_bench', fx, (i + 0.5) / n, 0, 0.6)
            f.seat(b, role='traveller')
    t = f.put('b', 'ticket_window', gap=0.7, front=0.8)
    if t:
        f.mark('counter', t)
        f.mark('register', t, out=-0.35, turn=0.0, item='till')
        f.mark('work', t, out=-0.4, turn=0.0, role='clerk')
    f.hang('l', 'departures_board', 2.2)
    f.hang('r', 'clock_wall', 2.4)
    f.any('lr', 'luggage')
    p = f.hang('r', 'telephone_wall', 1.25)
    if p:
        f.mark('phone', x=p['x'], y=p['y'], yaw=p['r'] + 180)


def r_lobby(f):
    d = f.any('blr', 'desk_front', gap=0.95, front=0.8)
    if d:
        d['fixed'] = 1
        f.mark('counter', d)
        f.mark('register', d, out=-0.4, turn=0.0, item='till')
        f.mark('work', d, out=-0.45, turn=0.0, role='clerk')
        f.on(d, 'telephone_desk', 0.8)
        f.mark('phone', d, along=0.8)
        f.hang(d['side'], 'key_rack', 1.3, 0.5)
    f.mid('rug', 0.6, 0.5, 0, 0)
    for s in 'lrf':
        f.seat(f.put(s, 'armchair'))
    f.seat(f.any('rl', 'sofa'))
    f.any('lrf', 'luggage')
    f.hang('l', 'picture_frame', 1.5)


def r_ward(f):
    for s in 'lr':
        n = max(1, int((f.x1 - f.x0 - 0.6) / 1.9))
        for i in range(n):
            b = f.put(s, 'hospital_bed', at=(i + 0.5) / n)
            if b:
                f.mark('bed', x=b['x'], y=b['y'], z=0.6, yaw=b['r'], role='patient')
    f.any('bf', 'medicine_cabinet')
    d = f.any('bf', 'desk_plain')
    if d:
        f.mark('work', d, role='nurse')


def r_surgery(f):
    t = f.mid('operating_table', 0.5, 0.5, 0)
    if t:
        t['fixed'] = 1
        f.mark('bed', x=t['x'], y=t['y'], z=0.95, yaw=t['r'], role='patient')
        f.mark('work', t, along=0.0, out=0.4, role='doctor')
    c = f.any('lrb', 'medicine_cabinet')
    if c:
        f.mark('loot', c, item='medicine')
    f.any('rlb', 'sink_bath')
    f.any('blr', 'desk_plain')
    f.any('fl', 'screen_folding')


def r_cell(f):
    b = f.any('blr', 'cell_bunk', front=0.3)
    if b:
        f.mark('bed', x=b['x'], y=b['y'], z=0.5, yaw=b['r'], role='prisoner')
    f.any('blr', 'cell_toilet', front=0.2)


def r_guard(f):
    d = desk(f, 'b', 'desk_front', phone=True, role='desk_sergeant', at=0.5) or f.any('blr', 'desk_front')
    if d:
        f.mark('counter', d)
    f.seat(f.any('lrf', 'bench_wood'), role='suspect')
    g = f.any('lrb', 'rifle_rack')
    if g:
        f.mark('loot', g, item='rifles')
    f.any('rlb', 'filing_cabinet')
    f.any('rlb', 'locker')
    f.hang('l', 'wanted_board', 1.3)
    f.hang('r', 'clock_wall', 2.0)
    f.hang('r', 'map_wall', 1.3)
    f.mark('guard', x=f.x1 - 0.7, y=f.y0 + 0.7, yaw=135, role='police')


def r_armoury(f):
    for s in 'lrlr':
        t = f.put(s, 'rifle_rack')
        if t:
            f.mark('loot', t, item='rifles')
    for s in 'blr':
        t = f.put(s, 'ammo_crates')
        if t:
            f.mark('loot', t, item='ammo')
    f.any('blr', 'locker')


def r_hall(f):
    if min(f.x1 - f.x0, f.y1 - f.y0) > 1.7:
        f.any('lrbf', 'coat_stand', front=0.8)
        f.any('rlbf', 'side_table', front=0.8)
    f.hang('l', 'picture_frame', 1.5)
    f.hang('b', 'picture_frame', 1.5)


def r_casino(f):
    for i, (fx, fy) in enumerate(((0.25, 0.3), (0.25, 0.75), (0.7, 0.3), (0.7, 0.75))):
        if (f.x1 - f.x0) * (f.y1 - f.y0) < 14 * (i + 1) and i:
            break
        t = f.mid('roulette_table' if i == 1 else 'table_poker', fx, fy, 0)
        f.chairs(t, 5 if i != 1 else 2, role='gambler')
        if t:
            f.mark('poker', t)
    for i in range(3):
        f.on(f.any('lr', 'side_table'), 'slot_machine')
    s = f.any('bl', 'safe_small')
    if s:
        f.mark('safe', s, item='casino')


def r_floor(f):
    """Dance floor: seats round the edge, a stage if there is no room for one next door."""
    n = max(2, int((f.x1 - f.x0) / 2.6))
    for s in 'lr':
        for i in range(n):
            t = f.put(s, 'table_round', at=(i + 0.5) / n, gap=0.5, front=0.6)
            f.chairs(t, 3, role='patron')
    f.mark('dance', x=f.room.cx, y=f.room.cy, yaw=0)
    f.mark('dance', x=f.room.cx + 1.2, y=f.room.cy - 1.0, yaw=90)
    f.mark('dance', x=f.room.cx - 1.2, y=f.room.cy + 1.0, yaw=200)


def r_stage(f):
    p = f.any('lb', 'piano_upright')
    if p:
        f.seat(f.before(p, 'bar_stool', 0.05), 0.5, role='pianist')
        f.mark('piano', p)
    f.any('rb', 'drum_kit', front=0.2)
    f.add('microphone_stand', f.x1 - 0.7, f.room.cy, 0, 0, block=0)
    f.mark('stand', x=f.x1 - 1.1, y=f.room.cy, yaw=0, role='singer')
    f.mark('stand', x=f.room.cx, y=f.y1 - 0.9, yaw=0, role='musician')


def r_auditorium(f):
    f.put('b', 'movie_screen', at=0.5, front=1.4)
    rows = int((f.x1 - f.x0 - 5.0) / 1.0)
    lanes = [1.6 + 2.45 * i for i in range(int((f.y1 - f.y0 - 1.9) / 2.45))]
    shift = (f.y1 - f.y0 - 1.0 - (len(lanes) * 2.45)) / 2
    for i in range(rows):
        for j, y in enumerate(lanes):
            px, py = f.x0 + 3.4 + i * 1.0, f.y0 + 0.75 + shift + (y - 0.4) + (0.95 if j >= len(lanes) / 2 and len(lanes) > 1 else 0) * 0
            if f._free(f._box(px, py, 2.4, 0.8, 180)):
                f.add('theatre_seats', px, py, 0, 180)
                f.mark('seat', x=px, y=py - 0.6, z=0.45, yaw=180, role='audience')
                f.mark('seat', x=px, y=py + 0.6, z=0.45, yaw=180, role='audience')
    if f.power:
        # Opal globes along both walls, turned down while the picture runs.
        for x in (f.x0 + 4.5 + 4.5 * i for i in range(int((f.x1 - f.x0 - 5.0) / 4.5) + 1)):
            for y, s, yaw in ((f.y0 + 0.02, 1, 90.0), (f.y1 - 0.02, -1, 270.0)):
                f.add('lamp_globe_wall', x, y, 2.3, yaw, block=0)
                f.lights.append(dict(x=round(x, 3), y=round(y + s * 0.42, 3), z=2.35, lm=230, k=2350, r=6.0, f=None, room=f.room.id))
        f.lamps(ROOM_LAMP['auditorium'])


def r_booth(f):
    p = f.any('frlb', 'projector' if f.room.label == 'projection' else 'ticket_window', front=0.4)
    if p:
        f.mark('work', p, out=0.4 if f.room.label != 'projection' else 0.3, role='projectionist' if f.room.label == 'projection' else 'clerk')
    if f.room.label == 'tickets' and p:
        f.on(p, 'cash_register')['z'] = 1.0
        f.mark('register', p, item='till')


def r_press(f):
    for i, n in enumerate(('printing_press', 'linotype', 'printing_press')):
        t = f.mid(n, 0.25 + 0.27 * i, 0.4, 90, 0.7)
        if t:
            f.mark('work', t, role='printer')
    for s in 'lrlr':
        f.put(s, 'type_case')
    f.any('blr', 'crate_stack')


def r_newsroom(f):
    n = max(2, int((f.x1 - f.x0) / 2.4))
    for i in range(n):
        for fy in (0.28, 0.72):
            t = f.mid('desk_plain', (i + 0.5) / n, fy, 0, 0.5)
            if t:
                f.on(t, 'typewriter')
                f.seat(f.before(t, 'chair_office', 0.0), role='reporter')
    for s in 'lr':
        f.put(s, 'filing_cabinet')
        f.put(s, 'bookcase')
    f.hang('b', 'clock_wall', 2.2)
    f.hang('l', 'map_wall', 1.4)


def r_gym(f):
    r = f.mid('boxing_ring', 0.35, 0.5, 0, 0.6)
    if r:
        f.mark('box', x=r['x'] + 3.0, y=r['y'], yaw=180)
    for i in range(3):
        b = f.any('lr', 'punch_bag', gap=0.5)
        if b:
            f.mark('work', b, role='boxer')
    for s in 'lrf':
        f.seat(f.put(s, 'bench_wood'), role='trainer')
    f.any('lr', 'locker')


def r_stable(f):
    n = max(1, int((f.x1 - f.x0) / 2.6))
    for s in 'lr':
        for i in range(n):
            u = (i + 1) / n
            x = f.x0 + (f.x1 - f.x0) * u
            y = f.y0 + 1.3 if s == 'l' else f.y1 - 1.3
            if i < n - 1 and f._free(f._box(x, y, 2.4, 0.15, 0)):
                f.add('stall', x, y, 0, 0)
            f.mark('animal', x=f.x0 + (f.x1 - f.x0) * (i + 0.5) / n, y=y, yaw=90 if s == 'l' else 270, item='horse')
    f.any('b', 'hay_stack')
    f.any('fb', 'feed_bin')
    f.hang('b', 'tack_wall', 1.2)


def r_barn(f):
    for s, n in (('l', 'hay_stack'), ('r', 'hay_stack'), ('l', 'plough'), ('r', 'feed_bin'), ('b', 'workbench'), ('r', 'barrel'), ('l', 'crate')):
        t = f.put(s, n)
        if t and n == 'hay_stack':
            f.mark('hide', t)
    b = f.any('lr', 'trunk')
    if b:
        f.mark('stash', b, item='barn')
    f.hang('b', 'tack_wall', 1.2)
    f.mark('car', x=f.room.cx, y=f.room.cy, yaw=0)


def r_bunk(f):
    n = max(1, int((f.x1 - f.x0) / 2.2))
    for s in 'lr':
        for i in range(n):
            b = f.put(s, 'bunk_double' if f.room.label != 'cots' else 'cot', at=(i + 0.5) / n)
            if b:
                f.mark('bed', x=b['x'], y=b['y'], z=0.5, yaw=b['r'])
    f.any('bf', 'trunk')
    t = f.mid('table_square', 0.5, 0.5, 0, 0.5)
    f.chairs(t, 2)
    f.any('bf', 'stove_pot')


def r_radio(f):
    c = f.any('blr', 'radio_desk', gap=0.7)
    if c:
        f.seat(f.before(c, 'chair_office', 0.05), role='announcer')
        f.mark('work', c, role='engineer')
        f.mark('radio', c)
    f.add('microphone_stand', f.room.cx, f.room.cy, 0, 180, block=0)
    f.any('lr', 'jukebox_phonograph')
    f.any('lrb', 'bookcase')
    f.any('blr', 'switchboard')


def r_bathhouse(f):
    n = max(1, int((f.x1 - f.x0) / 2.6))
    for s in 'lr':
        for i in range(n):
            b = f.put(s, 'bathtub', at=(i + 0.5) / n)
            if b:
                f.mark('wash', b, role='bather')
    p = f.mid('massage_table', 0.5, 0.5, 90)
    if p:
        f.mark('bed', x=p['x'], y=p['y'], z=0.8, yaw=p['r'])


def r_pool(f):
    n = max(1, int((f.x1 - f.x0) / 3.6))
    for i in range(n):
        t = f.mid('pool_table', (i + 0.5) / n, 0.5, 90 if f.y1 - f.y0 < 5.5 else 0, 0.8)
        if t:
            f.mark('pool', t)
    f.hang('l', 'cue_rack', 0.9)
    for s in 'lr':
        f.seat(f.put(s, 'bench_wood'), role='patron')
    c = f.any('blr', 'counter_shop')
    if c:
        f.on(c, 'cash_register')
        f.mark('counter', c)
        f.mark('register', c, item='till')


def r_shack(f):
    """One room to live in."""
    r_bed(f)
    s = f.any('lrbf', 'stove_pot')
    if s:
        f.mark('stove', s)
    t = f.any('flrb', 'table_kitchen')
    f.chairs(t, 2)
    if t:
        f.on(t, 'clutter_kitchen')
    f.hang('l', 'newspapers_wall', 0.3)
    f.hang('r', 'shelf_wall', 1.5)


def r_classroom(f):
    d = desk(f, 'b', at=0.5)
    for i in range(3):
        for fy in (0.25, 0.75):
            f.seat(f.mid('desk_plain', 0.45 + 0.22 * i, fy, 180, 0.35))
    f.hang('b', 'map_wall', 1.3)


def r_none(f):
    f.mark('stand', x=f.room.cx, y=f.room.cy, role='idle')


ROOMS = dict(shop=r_shop, cafe=r_cafe, bar=r_bar, banking=r_banking, public=r_banking, teller=r_teller, vault=r_vault, office=r_office, manager=r_office, records=r_store, living=r_living, dining=r_dining, kitchen=r_kitchen, pantry=r_store,
             bed=r_bed, bath=r_bath, wc=r_bath, storage=r_store, back=r_store, store=r_store, closet=r_store, cellar=r_cellar, still=r_still, hidden=r_store, warehouse=r_warehouse, garage=r_garage, work=r_garage, nave=r_nave, court=r_court, waiting=r_waiting,
             lobby=r_lobby, ward=r_ward, surgery=r_surgery, cell=r_cell, cellblock=r_none, guard=r_guard, armoury=r_armoury, hall=r_hall, landing=r_hall, casino=r_casino, floor=r_floor, stage=r_stage, auditorium=r_auditorium, booth=r_booth,
             press=r_press, newsroom=r_newsroom, gym=r_gym, stable=r_stable, barn=r_barn, bunk=r_bunk, radio=r_radio, bathhouse=r_bathhouse, pool=r_pool, barber=r_barber, shack=r_shack, dressing=r_dining, classroom=r_classroom, library=r_office)


def room_windows(plan, room):
    return any(w['room'] == room.id for w in plan.windows)


# ---- a second look, for houses that a person walks through one after another -----------------------------------------------------------
# A plain block without a model of its own, or something that belongs elsewhere.
PLAIN = {'rack_clothes', 'dress_form', 'mirror_tall', 'departures_board', 'hand_truck', 'gun_rack', 'icebox_soda', 'desk_front', 'switchboard', 'type_case', 'printing_press', 'linotype', 'phonograph_shelf', 'tool_board', 'locker', 'coffee_urn', 'pie_case', 'flag_stand'}
# What a shop of each trade has: shelves for its walls, things for its floor in this order, what lies on its counter, what is kept in its back room, what hangs there.
TRADE = {
    'general': ('shelf_goods', ['barrel_goods', 'sack_stack', 'milk_can', 'barrel', 'chair_ladder', 'chair_ladder', 'crate_large'], 'candy_jars', ['shelf_storage', 'sack_stack', 'barrel', 'crate_stack', 'milk_can', 'milk_can'], None),
    'bakery': ('shelf_goods', ['counter_glass', 'counter_glass', 'sack_stack', 'table_kitchen', 'milk_can', 'milk_can'], 'scale_counter', ['sack_stack', 'sack_stack', 'table_kitchen', 'stove_kitchen', 'milk_can', 'milk_can', 'barrel'], None),
    'feed': ('shelf_goods', ['sack_stack', 'sack_stack', 'feed_bin', 'sack_stack', 'milk_can', 'walking_plow', 'barrel'], 'scale_counter', ['sack_stack', 'sack_stack', 'sack_stack', 'feed_bin', 'barrel', 'milk_can'], None),
    'hardware': ('shelf_tools', ['barrel', 'barrel', 'workbench', 'grindstone', 'walking_plow', 'crate_large', 'oil_drum'], 'scale_counter', ['crate_large', 'shelf_storage', 'barrel', 'barrel', 'workbench', 'crate_stack'], 'tool_wall'),
    'parts': ('shelf_tools', ['tire_rack', 'tire_rack', 'workbench', 'engine_hoist', 'gas_welder', 'oil_cabinet', 'oil_drum', 'tyre_stack', 'oil_drum', 'tyre_stack'], None, ['tyre_stack', 'tyre_stack', 'oil_drum', 'oil_drum', 'shelf_storage', 'crate_large'], 'paper_tirechart'),
    'butcher': ('shelf_goods', ['meat_case', 'icebox', 'icebox', 'barrel', 'milk_can', 'table_kitchen'], 'scale_counter', ['icebox', 'icebox', 'icebox', 'barrel', 'table_kitchen'], None),
    'laundry': ('shelf_dry', ['washing_machine', 'washing_machine', 'ironing_table', 'ironing_table', 'washing_machine', 'stove_pot', 'chair_ladder'], None, ['washing_machine', 'washing_machine', 'stove_pot', 'shelf_storage', 'barrel'], None),
    'drugs': ('shelf_drugs', ['counter_glass', 'counter_glass', 'medicine_cabinet', 'table_round', 'bench_wood'], 'scale_counter', ['shelf_drugs', 'medicine_cabinet', 'crate_large', 'sink_kitchen', 'table_kitchen'], None),
    'dry': ('shelf_dry', ['table_display', 'counter_glass', 'sewing_table', 'table_display', 'chair_ladder', 'trunk'], None, ['shelf_storage', 'trunk', 'trunk', 'crate_large', 'sewing_table'], None),
    'shoes': ('shelf_shoes', ['bench_wood', 'counter_glass', 'workbench', 'sewing_table', 'bench_wood', 'chair_ladder', 'chair_ladder'], None, ['shelf_storage', 'workbench', 'crate_large', 'trunk'], None),
    'barber': (None, ['chair_ladder', 'chair_ladder', 'chair_ladder', 'stove_pot'], None, ['sink_kitchen', 'shelf_storage', 'washing_machine', 'stove_pot', 'cot'], None),
    'cafe': (None, [], None, ['icebox', 'sack_stack', 'barrel', 'milk_can', 'shelf_storage'], None),
    'bank': (None, [], None, ['shelf_storage', 'table_square', 'chair_ladder'], None),
    'train_station': (None, [], None, ['trunk', 'crate_large', 'trunk', 'milk_can', 'milk_can', 'barrel'], None),
    'home': (None, [], None, ['shelf_storage', 'trunk'], None),
}


BEDS = {'bed_double', 'bed_single', 'cot', 'cell_bunk', 'bunk_double', 'mattress_floor', 'hospital_bed', 'operating_table', 'massage_table'}


# The model for tools, cloth and shoes is a shelf without anything on it. What lies there, by trade; the first is the most frequent.
ON_SHELVES = {'hardware': ['cartons', 'good_bottle_oil', 'lantern_barn', 'good_jar_mason', 'good_box_shells', 'good_lunch_pail'], 'parts': ['good_bottle_oil', 'cartons', 'good_bottle_oil', 'good_jar_mason'], 'feed': ['cartons', 'good_jar_mason', 'lantern_barn'],
              'dry': ['cartons', 'cartons', 'good_box_soap', 'good_lunch_pail'], 'shoes': ['cartons'], 'laundry': ['good_box_soap', 'good_box_starch', 'cartons']}
LEVELS = (0.125, 0.505, 0.845, 1.145, 1.425)       # of that model, metres; the lowest is the highest


def stock(f, use, rnd):
    kinds = ON_SHELVES.get(use)
    for shelf in [i for i in f.items if i['n'] in ('shelf_tools', 'shelf_dry', 'shelf_shoes')] if kinds else ():
        for level in LEVELS:
            for lo, hi in ((-0.78, -0.05), (0.05, 0.78)):
                if rnd.random() < 0.25:
                    continue
                n = rnd.choice(kinds)
                w = ITEMS[n][0] + (0.04 if n != 'lantern_barn' else 0.1)
                if ITEMS[n][2] > 0.27 and level > 0.2:
                    # Too tall for the narrow ones.
                    n, w = 'cartons', 0.36
                fit = int((hi - lo) / w)
                for k in range(rnd.randint(1, min(4, fit)) if fit > 1 else fit):
                    x, y = f.point(shelf, -0.055, lo + w * (k + 0.5) if lo < 0 else hi - w * (k + 0.5))
                    f.add(n, x, y, level, shelf['r'] + rnd.uniform(-5, 5), block=0)


def better(f, use, name, rnd):
    """Fills what stayed empty, takes out what makes no sense here, and gives each trade its own things. Has dice of its own, so that the first plan of the house does not change."""
    kind, area = f.room.kind, f.room.w * f.room.d
    old, f.rnd = f.rnd, rnd
    has = lambda n: [i for i in f.items if i['n'] == n]

    def take(item):
        f.items[:] = [i for i in f.items if i is not item and i.get('at') != id(item) and not (i['z'] > 0.3 and i['z'] < 1.35 and not i.get('side') and math.hypot(i['x'] - item['x'], i['y'] - item['y']) < 0.75 and not i.get('b') and item.get('b'))]
        f.blocks[:] = [b for b in f.blocks if b[5] in f.items]
        ids = {id(i) for i in f.items}
        f.marks = [m for m in f.marks if m.get('of') is None or m['of'] in ids]
        f.lights = [l for l in f.lights if l.get('of') is None or l['of'] in ids]

    # Nothing new may stand where it shuts a door or a place of work off: the next wall is tried, or it stays away.
    put, mid, f.BED = f.put, f.mid, 1.6

    def tried(place):
        def go(*a, **k):
            before = len(f.flaws())
            t = place(*a, **k)
            if t and not t.get('b') and t['n'].startswith('chair') and any(q is not t and q['z'] < 0.1 and q['n'].startswith('chair') and math.hypot(q['x'] - t['x'], q['y'] - t['y']) < 0.62 for q in f.items):
                f.items[:] = [i for i in f.items if i is not t]
                return None
            if t and t.get('b') and (len(f.flaws()) > before or any(q is not t and not q.get('b') and q['z'] < 0.1 and q['n'].startswith(('chair', 'bar_stool')) and abs(q['x'] - t['x']) < 0.24 + (ITEMS[t['n']][1] if t['r'] % 180 < 1 else ITEMS[t['n']][0]) / 2 and abs(q['y'] - t['y']) < 0.24 + (ITEMS[t['n']][0] if t['r'] % 180 < 1 else ITEMS[t['n']][1]) / 2 for q in f.items)):
                f.items[:] = [i for i in f.items if i is not t]
                f.blocks[:] = [b for b in f.blocks if b[5] is not t]
                return None
            return t
        return go
    def clear(side, name, **k):
        if side == 'f' and kind in ('shop', 'barber'):
            # The show window has a sill inside.
            k['gap'] = 0.04
        # Not before a telephone, a clock or a picture that hangs there already.
        t = put(side, name, **k)
        leaf = lambda d: side == 'f' and d['axis'] == 'y' and d['x'] > f.room.cx and f.room.id in (d['a'], d['b']) and abs(d['y'] - t['u']) < (d['w'] + ITEMS[name][0]) / 2 + 0.25
        if t and any(leaf(d) for d in f.plan.doors) or t and any(s == side and abs(u - t['u']) < (w + ITEMS[name][0]) / 2 and z0 < ITEMS[name][2] + 0.4 * (z1 - z0 > 0.6) for s, u, w, z0, z1 in f.hung):
            f.items[:] = [i for i in f.items if i is not t]
            f.blocks[:] = [b for b in f.blocks if b[5] is not t]
            return None
        return t
    f.put, f.mid = tried(clear), tried(mid)
    if not any(i['n'] in BEDS for i in f.items):
        # The bed had to go, and the place to lie down hung in the air.
        f.marks = [m for m in f.marks if m['t'] != 'bed']
    for i in [i for i in f.items if i['n'] in PLAIN]:
        take(i)
    shelf, floor, on_counter, store, wall = TRADE.get(use, TRADE['general' if kind == 'shop' else 'home'])
    full = lambda: sum(ITEMS[b[5]['n']][0] * ITEMS[b[5]['n']][1] for b in f.blocks) / max(1.0, area)
    if kind == 'shop':
        if use not in ('dry', 'general', 'tailor', 'laundry'):
            for i in has('table_display'):
                take(i)
        if use in ('hardware', 'parts', 'feed'):
            for i in has('barrel_goods') + has('coffee_grinder') + has('candy_jars'):
                take(i)
        # Shelves along the walls where no window is, then in rows down the middle, back to back, with room to walk.
        for s in 'lrb':
            for _ in range(6):
                if len(has(shelf)) > (area / 11 if shelf in ('shelf_goods', 'shelf_drugs') else area / 20) or not f.put(s, shelf, front=0.7):
                    break
        rows = 0
        for fx in (0.52, 0.74, 0.3):
            for fy in (0.62, 0.72, 0.5, 0.36, 0.28):
                if len(has(shelf)) >= (max(6, area / 13) if shelf in ('shelf_goods', 'shelf_drugs') else 7) or full() > 0.16:
                    break
                w, d, _, _ = ITEMS[shelf]
                x, y = f.x0 + (f.x1 - f.x0) * fx, f.y0 + (f.y1 - f.y0) * fy
                if f._free(f._box(x, y, w, d * 2, 90.0), 0.8) and not any(m['t'] in ('work', 'register', 'stand', 'counter') and abs(m['x'] - x) < w / 2 + 0.3 and abs(m['y'] - y) < d + 0.3 for m in f.marks):
                    f.add(shelf, x, y + d / 2 + 0.01, 0, 90.0)
                    f.add(shelf, x, y - d / 2 - 0.01, 0, 270.0)
                    rows += 1
        for k, n in enumerate(floor):
            if full() > 0.19:
                break
            if len(has(n)) >= floor.count(n) + (n in ('barrel', 'milk_can')):
                continue
            t = f.any(rnd.sample('lrbf', 4), n, front=0.5) if n not in ('sack_stack', 'table_display', 'tire_rack', 'engine_hoist', 'walking_plow') else f.mid(n, rnd.uniform(0.25, 0.8), rnd.uniform(0.25, 0.75), rnd.choice((0.0, 90.0)), 0.8)
            t = t or f.any('lrbf', n, front=0.5)
            if t and n == 'workbench':
                f.on(t, 'clutter_workbench')
                f.mark('work', t, role='mechanic' if use == 'parts' else 'clerk')
            if t and n in ('bench_wood', 'chair_ladder'):
                f.seat(t, role='customer')
        for c in has('counter_shop'):
            if on_counter and not any(abs(i['x'] - c['x']) + abs(i['y'] - c['y']) < 0.7 and i['z'] > 0.5 for i in f.items):
                f.on(c, on_counter)
                break
        if wall:
            f.hang(rnd.choice('lrb'), wall, 1.3)
    elif kind in ('back', 'storage', 'store', 'closet', 'records'):
        keep = [m for m in f.marks if m['t'] == 'stash']
        for i in [i for i in f.items if i.get('b')]:
            take(i)
        if kind == 'records':
            store = ['filing_cabinet', 'filing_cabinet', 'filing_cabinet', 'bookcase', 'table_square', 'filing_cabinet']
        most = max(1, int(area / 3.2))
        for n in store[:most]:
            t = f.any(rnd.sample('blrf', 4), n, front=0.5)
            if t and n == 'table_square':
                f.on(t, 'clutter_papers')
            if t and n == 'workbench':
                f.on(t, 'clutter_workbench')
        first = next((i for i in f.items if i['n'] in ('shelf_storage', 'trunk', 'crate_large', 'icebox', 'filing_cabinet', 'sack_stack') and i.get('b')), None)
        if keep and first:
            f.mark('stash', first, item=keep[0].get('item', 'stock'))
    elif kind in ('office', 'manager', 'library'):
        desk_ = next((i for i in f.items if i['n'].startswith('desk')), None)
        if not desk_:
            for i in has('chair_office') + has('clutter_papers') + has('filing_cabinet')[1:]:
                take(i)
            desk_ = desk(f, 'b', phone=True, at=0.5) or desk(f, 'l', phone=True) or desk(f, 'r', phone=True)
            if not desk_:
                desk_ = f.any('blrf', 'desk_plain', front=0.7) or f.any('blrf', 'desk_banker', front=0.7)      # the second is low enough for a place under a window
                if desk_:
                    f.on(desk_, 'clutter_papers')
                    c = f.before(desk_, 'chair_office', 0.0)
                    f.seat(c, role='office')
        # Three cabinets, a bookcase and a coat stand in every back office of the street: now one or two cabinets and one thing that says whose office it is.
        for i in has('filing_cabinet')[1 + rnd.randrange(2):]:
            take(i)
        if use not in ('bank', 'office') and rnd.random() < 0.6:
            for i in has('bookcase'):
                take(i)
        own = {'parts': ['tyre_stack', 'oil_cabinet'], 'hardware': ['crate_large', 'stove_pot'], 'butcher': ['icebox', 'chair_ladder'], 'bakery': ['sack_stack', 'cot'], 'feed': ['sack_stack', 'armchair'], 'shoes': ['sewing_table', 'trunk'], 'home': ['bookcase', 'armchair'], 'bank': ['bookcase'],
               'train_station': ['trunk', 'bench_wood'], 'general': ['cot', 'sack_stack'], 'office': ['sofa_leather', 'bookcase']}.get(use, ['armchair', 'trunk'])
        for n in own:
            t = f.any(rnd.sample('lrf', 3), n, front=0.5)
            if t and n in ('armchair', 'sofa_leather', 'bench_wood', 'chair_ladder'):
                f.seat(t)
            if t and n == 'cot':
                f.mark('bed', x=t['x'], y=t['y'], z=0.5, yaw=t['r'])
        f.hang(rnd.choice('lr'), 'picture_diploma', 1.6)
    elif kind == 'kitchen' and f.room.label not in ('restaurant', 'hotel'):
        need = [n for n in ('stove_kitchen', 'sink_kitchen') if not has(n)]
        if need:
            for i in has('icebox') + has('cupboard') + has('table_kitchen'):
                take(i)
            for n, role in ((n, n) for n in need):
                t = f.any('blrf', n, front=0.5) or (n == 'stove_kitchen' and f.any('blrf', 'stove_pot', front=0.4)) or None
                if t:
                    f.mark('stove' if role == 'stove_kitchen' else 'work', t, role='cook')
            t = f.any('rlbf', 'table_kitchen', front=0.5)
            if t:
                f.on(t, 'clutter_kitchen')
                f.seat(f.before(t, 'chair_wood', 0.02))
            c = f.any('lrfb', 'cupboard', front=0.5) or f.any('lrfb', 'icebox', front=0.5)
            if c:
                f.mark('stash', c, item='flour_tin')
        if area > 35:
            t = f.mid('table_dining', 0.7, 0.5, 90.0, 0.8)
            f.chairs(t, 4)
            if t:
                f.on(t, 'clutter_plates')
            f.any('lrbf', rnd.choice(('washing_machine', 'milk_can')), front=0.5)
    elif kind == 'living' and area > 30:
        for n in rnd.sample(('piano_upright', 'sewing_table', 'bookcase', 'rocking_chair', 'trunk'), 3):
            t = f.any(rnd.sample('lrbf', 4), n, front=0.6)
            if t and n == 'piano_upright':
                f.mark('piano', t)
            if t and n == 'rocking_chair':
                f.seat(t)
        t = f.mid('table_square', 0.72, 0.5, 0, 0.8)
        f.chairs(t, 2 + 2 * rnd.randrange(2))
        if t:
            f.on(t, rnd.choice(('clutter_plates', 'newspapers')))
    elif kind == 'living':
        # Something in each parlour that the next one does not have.
        for i in has(rnd.choice(('armchair', 'radio_cabinet', 'rug')))[:1]:
            take(i)
        t = f.any(rnd.sample('lrbf', 4), rnd.choice(('sewing_table', 'bookcase', 'trunk', 'rocking_chair', 'nightstand')), front=0.45)
        if t and t['n'] == 'rocking_chair':
            f.seat(t)
        if t and t['n'] == 'nightstand':
            f.on(t, 'radio_cathedral' if f.power else 'clock_mantel')
    elif kind == 'bed' and not any(m['t'] == 'bed' for m in f.marks):
        for n in ('bed_single', 'cot') if min(f.x1 - f.x0, f.y1 - f.y0) > 1.5 else ('cot',):
            b = f.any('blrf', n, front=0.0)
            if b:
                f.mark('bed', x=b['x'], y=b['y'], z=0.5, yaw=b['r'])
                break
        else:
            t = f.any('blrf', 'trunk', front=0.3)
            if t:
                f.mark('stash', t, item='clothes')
    elif kind == 'waiting' and use == 'office':
        # An office and no railway station: desks where people work, a bench for those who wait.
        for n in ('ticket_window', 'luggage'):
            for i in has(n):
                take(i)
        for i in has('waiting_bench')[1:]:
            take(i)
        f.marks = [m for m in f.marks if m['t'] not in ('counter', 'register', 'work')]
        c = f.mid('counter_shop', 0.62, 0.5, 0.0, 0.8)
        if c:
            c['fixed'] = 1
            f.on(c, 'cash_register')
            f.mark('counter', c)
            f.mark('register', c, out=-0.4, turn=0.0, item='till')
            f.mark('work', c, out=-0.45, turn=0.0, role='clerk')
        phones = 'TELEPHONE' in (name or '').upper()
        for i in range(3):
            for fy in (0.22, 0.78):
                t = f.mid('desk_plain', 0.14 + 0.17 * i, fy, 0.0, 0.45)
                if t:
                    f.on(t, 'telephone_desk' if phones else 'typewriter' if (i + (fy > 0.5)) % 2 else 'newspapers', 0.1)
                    f.seat(f.before(t, 'chair_office', 0.0), role='reporter')
        if not phones:
            for n in ('newspapers', 'newspapers'):
                t = f.any('lrb', 'crate_large', front=0.5)
                f.on(t, n)
        f.any('lrb', 'bookcase', front=0.6)
    elif kind == 'barber':
        for i in has('barber_station')[3:]:
            take(i)
        for i in has('barber_chair')[3:]:
            take(i)
        for n in floor:
            t = f.any('rf', n, front=0.5)
            if t and n == 'chair_ladder':
                f.seat(t, role='customer')
        f.hang('b', 'picture_diploma', 1.6)
    elif kind == 'cell' and not has('cell_bunk'):
        for i in has('cell_toilet'):
            take(i)
        b = f.any('lrbf', 'cell_bunk', front=0.0)
        if not b:
            # Lengthwise in the corner; the windows are high.
            for y in (f.y1 - 0.42, f.y0 + 0.42):
                if f._free(f._box(f.x0 + 1.0, y, 0.78, 1.96, 0.0)):
                    b = f.add('cot', f.x0 + 1.0, y, 0, 0.0)
                    break
        f.any('lrb', 'cell_toilet', front=0.0)
        if b:
            f.mark('bed', x=b['x'], y=b['y'], z=0.5, yaw=b['r'], role='prisoner')
    elif kind in ('teller', 'vault'):
        for n in ('desk_plain', 'table_square'):
            for t in has(n):
                f.on(t, 'clutter_papers')
    elif kind in ('hall', 'landing') and area > 6 and not any(i.get('b') for i in f.items):
        t = f.any('lrbf', rnd.choice(('trunk', 'bookcase', 'nightstand', 'coat_stand')), front=0.6)
    if kind == 'bed' and area > 11:
        t = f.any(rnd.sample('lrbf', 4), rnd.choice(('trunk', 'washstand', 'rocking_chair', 'sewing_table', 'bookcase')), front=0.45)
        if t and t['n'] == 'rocking_chair':
            f.seat(t)
    if kind in ('shop', 'barber') and use in ('general', 'drugs', 'barber') and f.power and not any(m['t'] == 'radio' for m in f.marks):
        # Music comes from somewhere: a small radio at the end of a counter, away from the till (FBCAudioRadio::UpdateRooms plays at the mark).
        till = has('cash_register')
        spots = []
        for c in has('counter_shop'):
            for along in (-0.66, 0.66):
                x, y = f.point(c, -0.08, along)
                near = min([9.0] + [math.hypot(i['x'] - x, i['y'] - y) for i in f.items if i is not c and 0.5 < i['z'] < 1.4 and not i.get('side')])
                if near > 0.5:
                    spots.append((min([9.0] + [math.hypot(t['x'] - x, t['y'] - y) for t in till]), c, along))
        if spots:
            _, c, along = max(spots, key=lambda q: q[0])
            f.mark('radio', f.on(c, 'radio_cathedral', along, -0.08), out=0.55)
    # No table without a thing on it.
    for t in [i for i in f.items if i['n'] in ('table_round', 'table_square', 'table_kitchen', 'table_dining', 'desk_plain')]:
        if not any(i is not t and i['z'] > 0.5 and not i.get('side') and math.hypot(i['x'] - t['x'], i['y'] - t['y']) < 0.8 for i in f.items):
            f.on(t, {'bakery': 'clutter_kitchen', 'butcher': 'clutter_kitchen', 'drugs': 'clutter_papers', 'home': 'clutter_plates', 'cafe': 'clutter_plates'}.get(use, 'clutter_papers'))
    del f.put, f.mid
    f.rnd = old


def furnish(plan, room, rnd, power=True, wear=0.3, use=None, name=None, again=None):
    """Fills one room. Returns (markers, lights, removed pieces, flaws that are left)."""
    f = Furnisher(plan, room, rnd, power, wear)
    if room.kind not in ('stair', 'ladder', 'porch', 'tunnel'):
        ROOMS.get(room.kind, r_none)(f)
    if not f.lights:
        f.lamps(ROOM_LAMP.get(room.kind, 'bulb60'))
    gone = f.settle()
    for i in [i for i in f.items if i.get('at') and not any(id(t) == i['at'] for t in f.items)]:
        # The table had to go, and its chairs stood round nothing.
        f.items.remove(i)
        f.marks = [m for m in f.marks if m.get('of') != id(i)]
    if again:
        better(f, use, name, again)
        if not f.lights:
            f.lamps(ROOM_LAMP.get(room.kind, 'bulb60'))
        gone += f.settle()
    if again:
        stock(f, use, again)
        for m in f.marks:
            # Whoever stands somewhere stands on the floor and not in a table.
            if m['t'] in ('stand', 'work') and any(b[0] - 0.2 < m['x'] < b[2] + 0.2 and b[1] - 0.2 < m['y'] < b[3] + 0.2 and b[4] > 0.3 for b in f.blocks):
                spots = [(math.hypot(dx, dy), m['x'] + dx, m['y'] + dy) for dx in (k * 0.15 for k in range(-8, 9)) for dy in (k * 0.15 for k in range(-8, 9))]
                for _, x, y in sorted(spots):
                    if f._free((x - 0.22, y - 0.22, x + 0.22, y + 0.22), keeps=False):
                        m['x'], m['y'] = round(x, 3), round(y, 3)
                        break
    for i in f.items:
        i.pop('at', None)
    f.bright()
    f.cover()
    lost = {i for k, i in f.flaws() if k == 'mark' and f.marks[i]['t'] == 'cover'}
    f.marks = [m for i, m in enumerate(f.marks) if i not in lost]
    flaws = f.flaws()
    for m in f.marks:
        m.pop('of', None)
        m['z'] = round(m['z'] + room.z, 3)
    for l in f.lights:
        l.pop('of', None)
        l['z'] = round(l['z'] + room.z, 3)
        l['dark'] = not room_windows(plan, room)
        if 'top' in l:
            l['top'] = round(l['top'] + room.z, 3)
    for i in room.items:
        i['z'] = round(i['z'] + room.z, 3)
    return f.marks, f.lights, gone, flaws
