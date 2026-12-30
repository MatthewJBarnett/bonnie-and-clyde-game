"""Imports SourceArt/audio and builds sound classes, falloffs, reverbs, mixes, the engine MetaSound and the bank the game reads."""
import json
import os
import unreal

ROOT = '/Game/Generated/Audio'
BUSES = ['music', 'effects', 'ambience', 'voice', 'interface', 'radio']
# decay s, density, diffusion, gain, high-frequency ratio, first echoes, their delay s, late, its delay s, air
SPACES = {
    'open': (1.1, 0.25, 0.4, 0.10, 0.45, 0.05, 0.090, 0.25, 0.10, 0.990),
    'street': (1.3, 0.7, 0.7, 0.24, 0.70, 0.55, 0.028, 0.60, 0.020, 0.992),
    'woods': (1.0, 0.8, 1.0, 0.14, 0.40, 0.12, 0.040, 0.45, 0.030, 0.985),
    'hills': (2.6, 0.2, 0.3, 0.14, 0.40, 0.05, 0.250, 0.55, 0.100, 0.988),
    'room': (0.45, 1.0, 1.0, 0.30, 0.60, 0.90, 0.006, 0.80, 0.004, 0.994),
    'hall': (2.1, 1.0, 1.0, 0.30, 0.65, 0.40, 0.022, 1.00, 0.018, 0.993),
    'cave': (3.2, 1.0, 0.8, 0.38, 0.45, 0.60, 0.030, 1.20, 0.025, 0.990),
    'car': (0.12, 1.0, 1.0, 0.22, 0.35, 0.90, 0.002, 0.40, 0.001, 0.994),
}
# state: bus -> (volume, low-pass Hz)
STATES = {
    'menu': {'effects': (1.0, 2200.0), 'ambience': (1.0, 1800.0), 'voice': (1.0, 2600.0), 'radio': (1.0, 1800.0)},
    'cutscene': {'ambience': (0.8, 20000.0), 'radio': (0.0, 2000.0)},
    'focus': {'ambience': (0.7, 900.0), 'voice': (0.7, 1400.0), 'radio': (0.5, 900.0), 'music': (0.6, 1200.0)},
    'underwater': {'effects': (0.7, 450.0), 'ambience': (0.5, 300.0), 'voice': (0.5, 400.0), 'radio': (0.3, 300.0)},
    'concussed': {'effects': (0.45, 700.0), 'ambience': (0.3, 500.0), 'voice': (0.45, 800.0), 'radio': (0.3, 500.0), 'music': (0.4, 900.0)},
}

tools = unreal.AssetToolsHelpers.get_asset_tools()
library = unreal.EditorAssetLibrary


def asset(name, folder, cls, factory=None):
    """Loads the asset, or makes it."""
    path = folder + '/' + name
    if library.does_asset_exist(path):
        return library.load_asset(path)
    made = tools.create_asset(name, folder, cls, factory)
    if not made:
        raise RuntimeError('could not create ' + path)
    return made


def put(target, **values):
    """Sets properties one by one; a name this engine version does not have is reported and skipped."""
    for key, value in values.items():
        try:
            target.set_editor_property(key, value)
        except Exception as problem:
            unreal.log_warning('audio: %s.%s: %s' % (type(target).__name__, key, problem))


def save(thing):
    library.save_loaded_asset(thing, False)


def import_waves(source, manifest):
    """Imports what is new or changed. Returns file name -> SoundWave."""
    folder = ROOT + '/Waves'
    waves, tasks, stamps = {}, [], {}
    for sound in manifest['sounds']:
        for name in sound['files']:
            path = os.path.join(source, name)
            stem = 'S_' + os.path.splitext(name)[0]
            stamp = '%d_%d' % (os.path.getsize(path), int(os.path.getmtime(path)))
            stamps[name] = (stem, stamp)
            found = library.load_asset(folder + '/' + stem) if library.does_asset_exist(folder + '/' + stem) else None
            if found and library.get_metadata_tag(found, 'BCStamp') == stamp:
                continue
            task = unreal.AssetImportTask()
            put(task, filename=path, destination_path=folder, destination_name=stem, automated=True, replace_existing=True, save=False)
            tasks.append(task)
    with unreal.ScopedSlowTask(max(1, len(tasks) // 25 + 1), 'Importing sounds') as slow:
        slow.make_dialog(True)
        for start in range(0, len(tasks), 25):
            slow.enter_progress_frame(1)
            tools.import_asset_tasks(tasks[start:start + 25])
    for name, (stem, stamp) in stamps.items():
        wave = library.load_asset(folder + '/' + stem)
        if not wave:
            raise RuntimeError('not imported: ' + name)
        waves[name] = wave
    unreal.log('audio: %d files, %d imported' % (len(waves), len(tasks)))
    return waves, stamps


def build_classes():
    folder = ROOT + '/Mix'
    master = asset('SC_master', folder, unreal.SoundClass, unreal.SoundClassFactory())
    classes = {'master': master}
    for bus in BUSES:
        sound_class = asset('SC_' + bus, folder, unreal.SoundClass, unreal.SoundClassFactory())
        properties = sound_class.get_editor_property('properties')
        put(properties, volume=1.0, pitch=1.0, is_ui_sound=bus == 'interface', is_music=bus == 'music', reverb=bus not in ('music', 'interface'))
        put(sound_class, properties=properties, parent_class=master)
        classes[bus] = sound_class
    put(master, child_classes=[classes[bus] for bus in BUSES])
    for sound_class in classes.values():
        save(sound_class)
    return classes


def build_shapes(manifest):
    shapes = {}
    for shape in manifest['shapes']:
        near, far = shape['near'] * 100.0, shape['far'] * 100.0
        thing = asset('SA_' + shape['id'], ROOT + '/Mix', unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
        a = thing.get_editor_property('attenuation')
        put(a, attenuate=True, spatialize=True, distance_algorithm=unreal.AttenuationDistanceModel.NATURAL_SOUND, attenuation_shape=unreal.AttenuationShape.SPHERE,
            attenuation_shape_extents=unreal.Vector(near, 0.0, 0.0), falloff_distance=far - near, d_b_attenuation_at_max=-54.0,
            spatialization_algorithm=unreal.SoundSpatializationAlgorithm.SPATIALIZATION_DEFAULT, stereo_spread=300.0)
        # Air takes the high notes: by 1 km only thunder and bells are left
        put(a, attenuate_with_lpf=True, lpf_radius_min=near, lpf_radius_max=max(far, 40000.0), lpf_frequency_at_min=20000.0, lpf_frequency_at_max=1400.0 if far > 60000.0 else 2600.0)
        occludes = shape['id'] not in ('sky', 'vast')
        put(a, enable_occlusion=occludes, occlusion_trace_channel=unreal.CollisionChannel.ECC_VISIBILITY, occlusion_low_pass_filter_frequency=1100.0,
            occlusion_volume_attenuation=0.55, occlusion_interpolation_time=0.18, use_complex_collision_for_occlusion=False)
        put(a, enable_reverb_send=True, reverb_send_method=unreal.ReverbSendMethod.LINEAR, reverb_wet_level_min=0.25, reverb_wet_level_max=0.8, reverb_distance_min=near, reverb_distance_max=min(far, 12000.0))
        put(a, enable_listener_focus=False)
        put(thing, attenuation=a)
        save(thing)
        shapes[shape['id']] = thing
    return shapes


def build_spaces():
    spaces = {}
    for name, (decay, density, diffusion, gain, high, early, early_delay, late, late_delay, air) in SPACES.items():
        effect = asset('RE_' + name, ROOT + '/Mix', unreal.ReverbEffect, unreal.ReverbEffectFactory())
        put(effect, density=density, diffusion=diffusion, gain=gain, gain_hf=0.7, decay_time=decay, decay_hf_ratio=high, reflections_gain=early, reflections_delay=early_delay,
            late_gain=late, late_delay=late_delay, air_absorption_gain_hf=air)
        save(effect)
        spaces[name] = effect
    return spaces


def build_mixes(classes):
    folder = ROOT + '/Mix'
    fader = asset('SM_faders', folder, unreal.SoundMix, unreal.SoundMixFactory())
    put(fader, initial_delay=0.0, fade_in_time=0.0, duration=-1.0, fade_out_time=0.0)
    save(fader)
    states = {}
    for name, buses in STATES.items():
        mix = asset('SM_' + name, folder, unreal.SoundMix, unreal.SoundMixFactory())
        adjusters = []
        for bus, (volume, cut) in buses.items():
            adjuster = unreal.SoundClassAdjuster()
            put(adjuster, sound_class_object=classes[bus], volume_adjuster=volume, pitch_adjuster=1.0, low_pass_filter_frequency=cut, apply_to_children=False)
            adjusters.append(adjuster)
        put(mix, sound_class_effects=adjusters, initial_delay=0.0, fade_in_time=0.05 if name == 'concussed' else 0.3, duration=-1.0, fade_out_time=1.6 if name == 'concussed' else 0.4)
        save(mix)
        states[name] = mix
    return fader, states


def build_engine():
    """MS_Engine: eight looping wave players, each with a gain, summed to one mono voice. The game sets waves, gains and pitches."""
    name, folder = 'MS_Engine', ROOT + '/MetaSounds'
    path = folder + '/' + name
    if library.does_asset_exist(path):
        return library.load_asset(path)
    builders = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    editor = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
    good = unreal.MetaSoundBuilderResult.SUCCEEDED

    def ok(answer, what):
        """Python hands back the result last, after whatever else the function returns."""
        parts = answer if isinstance(answer, tuple) else (answer,)
        if parts[-1] != good:
            raise RuntimeError('MetaSound: ' + what)
        return parts[0] if len(parts) == 2 else parts[:-1]

    def node(space, kind, variant):
        return ok(builder.add_node_by_class_name(unreal.MetasoundFrontendClassName(space, kind, variant), 1), 'no node %s.%s.%s' % (space, kind, variant))

    def pin_in(handle, pin):
        return ok(builder.find_node_input_by_name(handle, pin), 'no input ' + pin)

    def pin_out(handle, pin):
        return ok(builder.find_node_output_by_name(handle, pin), 'no output ' + pin)

    def feed(input_name, data_type, literal, target):
        ok(builder.add_graph_input_node(input_name, data_type, literal), 'input ' + input_name)
        ok(builder.connect_node_input_to_graph_input(input_name, target), 'wire ' + input_name)

    def number(value):
        answer = builders.create_float_meta_sound_literal(value)
        return answer[0] if isinstance(answer, tuple) else answer

    def yes():
        answer = builders.create_bool_meta_sound_literal(True)
        return answer[0] if isinstance(answer, tuple) else answer

    def no_wave():
        answer = builders.create_object_meta_sound_literal(None)
        return answer[0] if isinstance(answer, tuple) else answer

    builder, on_play, _finished, audio_outs = ok(builders.create_source_builder(name, unreal.MetaSoundOutputAudioFormat.MONO, False), 'source')
    total = None
    for layer in range(4):
        ok(builder.add_graph_input_node('Pitch%d' % layer, 'Float', number(0.0)), 'pitch')
    for layer in range(4):
        for side in ('On', 'Off'):
            player = node('UE', 'Wave Player', 'Mono')
            ok(builder.connect_nodes(on_play, pin_in(player, 'Play')), 'play')
            ok(builder.set_node_input_default(pin_in(player, 'Loop'), yes()), 'loop')
            feed('%s%d' % (side, layer), 'WaveAsset', no_wave(), pin_in(player, 'Wave Asset'))
            ok(builder.connect_node_input_to_graph_input('Pitch%d' % layer, pin_in(player, 'Pitch Shift')), 'pitch wire')
            gain = node('UE', 'Multiply', 'Audio by Float')
            ok(builder.connect_nodes(pin_out(player, 'Out Mono'), pin_in(gain, 'PrimaryOperand')), 'gain')
            feed('Gain%s%d' % (side, layer), 'Float', number(0.0), pin_in(gain, 'AdditionalOperands'))
            voice = pin_out(gain, 'Out')
            if total is None:
                total = voice
            else:
                both = node('UE', 'Add', 'Audio')
                ok(builder.connect_nodes(total, pin_in(both, 'PrimaryOperand')), 'sum')
                ok(builder.connect_nodes(voice, pin_in(both, 'AdditionalOperands')), 'sum')
                total = pin_out(both, 'Out')
    ok(builder.connect_nodes(total, audio_outs[0]), 'out')
    ok(editor.build_to_asset(builder, 'Bonnie and Clyde', name, folder), 'asset')
    made = library.load_asset(path)
    save(made)
    return made


def build():
    source = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'SourceArt', 'audio')
    with open(os.path.join(source, 'manifest.json'), encoding='utf-8') as file:
        manifest = json.load(file)
    waves, stamps = import_waves(source, manifest)
    classes, shapes, spaces = build_classes(), build_shapes(manifest), build_spaces()
    fader, states = build_mixes(classes)

    entries = []
    for sound in manifest['sounds']:
        takes = []
        for name in sound['files']:
            wave = waves[name]
            stem, stamp = stamps[name]
            if library.get_metadata_tag(wave, 'BCStamp') != stamp:
                big = sound['seconds'] > 12.0
                put(wave, looping=bool(sound['loop']), sound_class_object=classes[sound['bus']], attenuation_settings=shapes.get(sound['shape']),
                    compression_quality=60 if big else 80,
                    loading_behavior=unreal.SoundWaveLoadingBehavior.LOAD_ON_DEMAND if big else unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD,
                    virtualization_mode=unreal.VirtualizationMode.PLAY_WHEN_SILENT if sound['id'].startswith('mus_') else unreal.VirtualizationMode.RESTART if sound['loop'] else unreal.VirtualizationMode.DISABLED)
                library.set_metadata_tag(wave, 'BCStamp', stamp)
                save(wave)
            takes.append(wave)
        entry = unreal.BCSoundEntry()
        put(entry, id=sound['id'], takes=takes, bus=sound['bus'], shape=sound['shape'], volume=sound['volume'], pitch_spread=sound['pitch'], priority=sound['priority'], limit=sound['limit'],
            gap=sound['gap'], seconds=sound['seconds'], duck=sound['duck'], loop=bool(sound['loop']), delayed=bool(sound['delayed']), caption=sound.get('caption', ''))
        entries.append(entry)

    engines = []
    for item in manifest['engines']:
        entry = unreal.BCEngineEntry()
        put(entry, id=item['id'], rpm=[float(r) for r in item['rpm']])
        engines.append(entry)
    stations = []
    for item in manifest['stations']:
        entry = unreal.BCStationEntry()
        put(entry, id=item['id'], name=item['name'], items=item['items'])
        stations.append(entry)

    try:
        engine_source = build_engine()
    except Exception as problem:
        # The game then plays the eight loops as separate voices
        unreal.log_warning('audio: no engine MetaSound: %s' % problem)
        engine_source = None

    factory = unreal.DataAssetFactory()
    put(factory, data_asset_class=unreal.BCAudioBank)
    bank = asset('DA_AudioBank', ROOT, unreal.BCAudioBank, factory)
    put(bank, sounds=entries, engines=engines, stations=stations, shapes=shapes, classes=classes, spaces=spaces, fader_mix=fader, states=states, engine_source=engine_source)
    save(bank)
    unreal.log('audio: bank with %d sounds' % len(entries))
