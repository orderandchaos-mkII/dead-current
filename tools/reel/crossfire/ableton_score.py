"""Generate an Ableton Live 12 Standard project for Dead Current · Crossfire.

150 BPM, 56 bars (224 beats = 89.600s exact), locked to cut.tsv.
Direct darksynth-club sibling to Channel-Seven.wav (Throughborn) and
The-Last-Broadcast.wav:
  - Dark F# Phrygian / horror-club harmony: F#m -> D -> G (Phrygian bII!) -> F / C# -> F#m
  - Relentless 16th-note sidechain-pumped saw+sub Motor Bass (octave snaps & Phrygian bII turns)
  - Heavy detuned low-mid Horror Brass slabs (sidechain-pumped, dark low-passed — ZERO airy pads)
  - Cold dark metallic FM Pendulum sequencer (F#-C#-F#-G-F#-C#-A-G Phrygian menace)
  - Snarling MONO portamento Cry Lead (baritone/tenor register, saturated, tragic Phrygian lines)
  - Heavy DMX kick + tight gated LinnDrum snare + dark low-passed 16th hats + cascading DMX toms
  - Hard dynamic cuts & claustrophobic bunker breakdowns synced to every cut.tsv beat.

Uses ONLY Ableton Live 12 Standard stock devices & Core Library samples.

Run:
    python3 tools/reel/crossfire/ableton_score.py
Output:
    ableton/Dead-Current-Crossfire/Dead-Current-Crossfire.als
"""
from __future__ import annotations
import copy
import gzip
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[3]
TEMPLATE_ALS = ROOT / 'ableton/Untitled Project/Untitled.als'
CORE_LIB = Path('/Applications/Ableton Live 12 Standard.app/Contents/App-Resources/Core Library')
OUT_DIR = ROOT / 'ableton/Dead-Current-Crossfire'
OUT_ALS = OUT_DIR / 'Dead-Current-Crossfire.als'

BPM = 150.0
BARS = 56
TOTAL_BEATS = BARS * 4.0  # 224.0 beats = 89.600 seconds exact at 150 BPM

# Exact cut.tsv scene markers (frame / 12.0 = beat at 150 BPM, 30 fps)
LOCATORS = [
    (0.0,   '0:00.0 Undertide Cold Open'),
    (5.0,   '0:02.0 CROSSFIRE Glitch Drop'),
    (12.0,  '0:04.8 Field Atlas (Motor Pulse)'),
    (22.0,  '0:08.8 Ice Docks Approach'),
    (28.0,  '0:11.2 Lamplighter Reveal'),
    (32.0,  '0:12.8 LAMPLIGHTER Card'),
    (36.0,  '0:14.4 Workbench (Industrial Stomp)'),
    (42.0,  '0:16.8 Exploded View'),
    (48.0,  '0:19.2 4x Reloads (Bunker Breakdown)'),
    (56.0,  '0:22.4 DROP 1: Ice Docks Firefight'),
    (80.0,  '0:32.0 Vesper Loot Drag (Half-Time)'),
    (88.0,  '0:35.2 Spindle Works Phrygian Chase'),
    (104.0, '0:41.6 KILN OX Boss Card'),
    (112.0, '0:44.8 Aerial Split & Bunker Breakdown'),
    (132.0, '0:52.8 Buildup -> Flanker'),
    (144.0, '0:57.6 DROP 2: Kiln Ox Boss Duel'),
    (168.0, '1:07.2 Horror Montage'),
    (184.0, '1:13.6 East Ferry Heartbeat'),
    (200.0, '1:20.0 Undertide Bite (Silence)'),
    (204.0, '1:21.6 DEAD CURRENT Dark Finale'),
    (214.0, '1:25.6 Play The Demo'),
    (224.0, '1:29.6 End (89.6s)'),
]


def load_xml(path: Path) -> ET.Element:
    with gzip.open(path, 'rb') as f:
        return ET.parse(f).getroot()


def strip_key_midi(el: ET.Element) -> None:
    """Remove orphaned Rack Macro bindings (<KeyMidi Channel=16>) when extracting a device."""
    for parent in el.iter():
        for child in list(parent):
            if child.tag == 'KeyMidi':
                parent.remove(child)


def load_device_preset(rel_path: str) -> ET.Element:
    p = CORE_LIB / rel_path
    if not p.exists():
        raise FileNotFoundError(f'Missing Ableton Core Library preset: {p}')
    root = load_xml(p)
    children = list(root)
    assert len(children) == 1, f'Unexpected preset structure in {rel_path}'
    strip_key_midi(children[0])
    return children[0]


def db(x: float) -> float:
    return 10.0 ** (x / 20.0)


def set_val(parent: ET.Element, path: str, value: str | float | int, required: bool = False) -> None:
    el = parent.find(path)
    if el is None:
        if required:
            raise KeyError(f'Missing XML path {path} in <{parent.tag}>')
        return
    el.attrib['Value'] = str(value)


def set_param(device: ET.Element, param_name: str, value: str | float | int) -> None:
    """Set a Drift/effect parameter (handles both <Param><Manual Value=.../> and <Param Value=.../>)."""
    node = device.find(f'./{param_name}')
    if node is None:
        raise KeyError(f'Parameter {param_name} not found in <{device.tag}>')
    manual = node.find('./Manual')
    if manual is not None:
        manual.attrib['Value'] = str(value)
    else:
        node.attrib['Value'] = str(value)


def make_dark_reverb(decay_ms: float, room_size: float, mix_direct: float, mix_wet: float) -> ET.Element:
    """Dark concrete bunker reverb — heavily low-passed so there is ZERO airy shimmer."""
    rev = load_device_preset('Devices/Audio Effects/Reverb/Hall/Dark Hall.adv')
    set_val(rev, './DecayTime/Manual', f'{decay_ms:.1f}', required=True)
    set_val(rev, './RoomSize/Manual', f'{room_size:.1f}', required=True)
    set_val(rev, './ShelfHighOn/Manual', 'true', required=True)
    set_val(rev, './ShelfHiFreq/Manual', '580.0', required=True)
    set_val(rev, './ShelfHiGain/Manual', '0.16', required=True)
    set_val(rev, './MixDirect/Manual', f'{mix_direct:.4f}', required=True)
    set_val(rev, './MixReflect/Manual', f'{mix_wet:.4f}', required=True)
    set_val(rev, './MixDiffuse/Manual', f'{mix_wet:.4f}', required=True)
    return rev


def make_saturator(pre_db: float, dry_wet: float) -> ET.Element:
    sat = load_device_preset('Devices/Audio Effects/Saturator/A Bit Warmer.adv')
    set_val(sat, './PreDrive/Manual', f'{pre_db:.2f}', required=True)
    set_val(sat, './PostDrive/Manual', f'{-pre_db * 0.76:.2f}', required=True)
    set_val(sat, './DryWet/Manual', f'{dry_wet:.3f}', required=True)
    return sat


def make_dark_filter(freq_hz: float, res: float = 0.16, drive: float = 0.22) -> ET.Element:
    """Analog low-pass filter with soft-clip grit to kill airy top-end sheen."""
    af = load_device_preset('Devices/Audio Effects/Auto Filter/Tops Off & Crunch.adv')
    set_val(af, './Filter_Frequency/Manual', f'{freq_hz:.1f}', required=True)
    set_val(af, './Filter_Resonance/Manual', f'{res:.3f}', required=True)
    set_val(af, './Filter_Drive/Manual', f'{drive:.3f}', required=True)
    set_val(af, './Lfo_Amount/Manual', '0.0', required=True)
    set_val(af, './SoftClipOn/Manual', 'true', required=True)
    set_val(af, './Output/Manual', '0.7079', required=True)
    set_val(af, './DryWet/Manual', '1.0', required=True)
    return af


def make_sidechain_pump(amount: float) -> ET.Element:
    """1/4-note beat-locked sidechain pump (like Channel-Seven's squeeze) via AutoPan2 Tremolo."""
    ap = load_device_preset('Devices/Audio Effects/Auto Pan-Tremolo/Trem Ghost Pump.adv')
    set_val(ap, './Modulation_Amount/Manual', f'{amount:.3f}', required=True)
    return ap


def make_chorus(preset_rel: str, dry_wet: float) -> ET.Element:
    c = load_device_preset(preset_rel)
    set_val(c, './DryWet/Manual', f'{dry_wet:.3f}', required=True)
    return c


def make_return_delay() -> ET.Element:
    """Dark, muffled dotted-8th stereo ping-pong delay for Return B (100% wet)."""
    d = load_device_preset('Devices/Audio Effects/Delay/Clean Delay/Dotted 8th Note.adv')
    set_val(d, './DelayLine_PingPong/Manual', 'true', required=True)
    set_val(d, './Feedback/Manual', '0.26', required=True)
    set_val(d, './Filter_On/Manual', 'true', required=True)
    set_val(d, './Filter_Frequency/Manual', '920.0', required=True)
    set_val(d, './Filter_Bandwidth/Manual', '2.5', required=True)
    set_val(d, './DryWet/Manual', '1.0', required=True)
    return d


def make_drift(preset_rel: str, params: dict[str, str | float | int]) -> ET.Element:
    """Load a Drift preset and enforce strict tuning, envelope, filter, and voice hygiene."""
    d = load_device_preset(preset_rel)
    defaults: dict[str, str | float | int] = {
        'Global_Transpose': 0,
        'Global_Envelope2Mode': 0,
        'PitchModulation_Amount1': 0,
        'PitchModulation_Amount2': 0,
        'Filter_ModAmount2': 0.0,
        'Global_DriftDepth': 0.08,
    }
    defaults.update(params)
    for k, v in defaults.items():
        set_param(d, k, v)
    return d


def load_drum_simpler_from_kit(kit_rel: str, target_midi_note: int, vol_db: float = -6.0) -> ET.Element:
    root = load_xml(CORE_LIB / kit_rel)
    want_raw = 128 - target_midi_note
    for bp in root.findall('.//BranchPresets/DrumBranchPreset'):
        rn = bp.find('.//ZoneSettings/ReceivingNote')
        if rn is not None and int(rn.attrib['Value']) == want_raw:
            simp = next(bp.iter('OriginalSimpler'), None)
            if simp is not None:
                out = copy.deepcopy(simp)
                strip_key_midi(out)
                set_val(out, './Player/MultiSampleMap/SampleParts/MultiSamplePart/Volume/Manual', '1')
                set_val(out, './VolumeAndPan/Volume/Manual', f'{vol_db:.2f}')
                return out
    raise ValueError(f'Note {target_midi_note} not found in {kit_rel}')


def make_drum_rack(dgd_template: ET.Element, branch_template: ET.Element,
                   pads: list[tuple[int, str, str, int, float, float]]) -> ET.Element:
    dgd = copy.deepcopy(dgd_template)
    branches = dgd.find('./Branches')
    branches.clear()
    for idx, (note, label, kit_rel, kit_note, vol, pan) in enumerate(pads):
        br = copy.deepcopy(branch_template)
        br.attrib['Id'] = str(idx)
        set_val(br, './Name/EffectiveName', label)
        set_val(br, './Name/UserName', label)
        set_val(br, './BranchInfo/ReceivingNote', 128 - note)
        set_val(br, './BranchInfo/SendingNote', 60)
        set_val(br, './BranchInfo/ChokeGroup', 1 if note in (42, 46) else 0)
        set_val(br, './MixerDevice/Volume/Manual', f'{vol:.6f}')
        set_val(br, './MixerDevice/Panorama/Manual', f'{pan:.6f}')
        devs = br.find('./DeviceChain/MidiToAudioDeviceChain/Devices')
        devs.clear()
        simp = load_drum_simpler_from_kit(kit_rel, kit_note)
        simp.attrib['Id'] = '0'
        devs.append(simp)
        branches.append(br)
    return dgd


def make_midi_clip(clip_template: ET.Element, clip_id: int, start: float, end: float,
                   name: str, color: int, notes: list[tuple[float, int, float, int]]) -> ET.Element:
    c = copy.deepcopy(clip_template)
    c.attrib['Id'] = str(clip_id)
    c.attrib['Time'] = f'{start:.6f}'
    set_val(c, './CurrentStart', f'{start:.6f}')
    set_val(c, './CurrentEnd', f'{end:.6f}')
    set_val(c, './Name', name)
    set_val(c, './Color', color)
    length = end - start
    loop = c.find('./Loop')
    set_val(loop, './LoopStart', '0')
    set_val(loop, './LoopEnd', f'{length:.6f}')
    set_val(loop, './StartRelative', '0')
    set_val(loop, './LoopOn', 'false')
    set_val(loop, './OutMarker', f'{length:.6f}')
    set_val(loop, './HiddenLoopStart', '0')
    set_val(loop, './HiddenLoopEnd', f'{length:.6f}')

    env = c.find('./Envelopes/Envelopes')
    if env is not None:
        env.clear()
    pnes = c.find('./Notes/PerNoteEventStore/EventLists')
    if pnes is not None:
        pnes.clear()

    kts = c.find('./Notes/KeyTracks')
    kts.clear()
    by_pitch: dict[int, list[tuple[float, float, int]]] = {}
    for t, pitch, dur, vel in notes:
        if 0.0 <= t < length - 1e-4:
            clipped_dur = max(0.05, min(dur, length - t))
            by_pitch.setdefault(int(pitch), []).append((t, clipped_dur, max(1, min(127, int(vel)))))

    note_id = 1
    for kt_idx, pitch in enumerate(sorted(by_pitch)):
        kt = ET.SubElement(kts, 'KeyTrack', {'Id': str(kt_idx)})
        nl = ET.SubElement(kt, 'Notes')
        for t, dur, vel in sorted(by_pitch[pitch]):
            ET.SubElement(nl, 'MidiNoteEvent', {
                'Time': f'{t:.6f}',
                'Duration': f'{dur:.6f}',
                'Velocity': str(vel),
                'OffVelocity': '0',
                'NoteId': str(note_id),
            })
            note_id += 1
        ET.SubElement(kt, 'MidiKey', {'Value': str(pitch)})
    return c


def compose_tracks() -> dict[str, list[tuple[float, int, float, int]]]:
    """Channel-Seven / Dead Current dark horror-synth club score (150 BPM, 56 bars).

    Core harmonic signature from Channel-Seven.wav:
      F#m (42) -> D (38) -> G (43, Phrygian bII!) -> F (41, dark chromatic drop!) / C# (37) -> F#m (42)
    Combined with:
      - Relentless 16th-note Motor Bass with octave snaps (j in 3,6,9,13), 5th accents (11), bII turns (14)
      - Heavy detuned low-mid Horror Brass slabs (0, 7, 12, 15/16) — dark & visceral, NOT airy pads
      - Cold metallic Phrygian Pendulum sequencer ([F#, C#, F#, G, F#, C#, A, G] in dark mid register)
      - Snarling portamento Cry Lead directly echoing Channel Seven's sinister falling minor phrases
      - Strict clarity: Pendulum and Cry Lead never crowd each other (mutually exclusive by bar!).
    """
    kick: list[tuple[float, int, float, int]] = []
    snare: list[tuple[float, int, float, int]] = []
    perc: list[tuple[float, int, float, int]] = []   # 37=rim, 39=clap, 42=ch, 46=oh, 49=crash
    toms: list[tuple[float, int, float, int]] = []   # 40..47 DMX toms
    bass: list[tuple[float, int, float, int]] = []   # MONO 16th Motor Bass (MIDI 37..55, built-in -1 oct sub)
    brass: list[tuple[float, int, float, int]] = []  # Heavy low-mid Horror Brass slabs (MIDI 37..58)
    pend: list[tuple[float, int, float, int]] = []   # Cold metallic Phrygian Pendulum (MIDI 54..69)
    lead: list[tuple[float, int, float, int]] = []   # MONO snarling portamento Cry Lead (MIDI 54..73)

    # Roots in the heavy club chest/sub register (Osc1=root, Osc2=-1 oct sub at 34..61 Hz!)
    R_Cs = 37  # C#2 (sub 34.6 Hz — dark dominant V!)
    R_D  = 38  # D2  (sub 36.7 Hz — dark submediant bVI!)
    R_E  = 40  # E2  (sub 41.2 Hz — dark minor vii!)
    R_F  = 41  # F2  (sub 43.7 Hz — Channel-Seven chromatic dark drop!)
    R_Fs = 42  # F#2 (sub 46.2 Hz — monolithic tonic!)
    R_G  = 43  # G2  (sub 49.0 Hz — Channel-Seven Phrygian bII!)
    R_B  = 47  # B2  (sub 61.7 Hz — dark minor iv!)

    # Channel-Seven low-mid Horror Brass shapes (heavy 0, 7, 12 + dark minor/5th colour — ZERO airy voicing!)
    BRASS_VOICING = {
        R_Fs: (42, 49, 54, 57),  # F#m (F#2, C#3, F#3, A3)
        R_D:  (38, 45, 50, 54),  # D   (D2,  A2,  D3,  F#3)
        R_G:  (43, 50, 55, 59),  # G   (G2,  D3,  G3,  B3 — Phrygian bII!)
        R_F:  (41, 48, 53, 56),  # Fm  (F2,  C3,  F3,  Ab3 — pure dark horror drop!)
        R_Cs: (37, 44, 49, 53),  # C#  (C#2, G#2, C#3, F3 — sinister harmonic-minor V pull!)
        R_E:  (40, 47, 52, 55),  # Em  (E2,  B2,  E3,  G3 — dark minor!)
        R_B:  (47, 50, 54, 59),  # Bm  (B2,  D3,  F#3, B3)
    }

    def add_brass(q: float, root: int, dur: float = 2.6, vel: int = 104, rehit: bool = False):
        """Heavy detuned Channel-Seven horror brass slab (hits hard on downbeat, optional stab on 2.5)."""
        for n in BRASS_VOICING[root]:
            brass.append((q, n, dur, vel))
        if rehit:
            for n in BRASS_VOICING[root]:
                brass.append((q + 2.5, n, 1.2, vel - 12))

    def club_drums(q: float, bar_idx: int, density: int = 2, is_fill: bool = False):
        """Channel-Seven punchy industrial-80s club drums (syncopated ghost kicks + tight 16th hats)."""
        if is_fill:
            # Kick/snare step aside on beats 2..4 so the DMX tom cascade hits HUGE!
            kick.append((q, 60, 0.28, 124))
            kick.append((q + 1.0, 60, 0.28, 120))
            snare.append((q + 1.0, 60, 0.30, 122))
            perc.append((q + 1.0, 39, 0.22, 110))
            for s in range(8):
                perc.append((q + s * 0.25, 46 if s % 4 == 2 else 42,
                             0.22 if s % 4 == 2 else 0.08,
                             96 if s % 4 == 2 else (68 if s % 4 == 0 else 48)))
            return

        # 4-on-the-floor stomp + Channel-Seven syncopated push kicks on odd bars
        for off in (0.0, 1.0, 2.0, 3.0):
            kick.append((q + off, 60, 0.28, 124 if density >= 2 else 118))
        if density >= 2 and bar_idx % 2 == 1:
            kick.append((q + 2.5, 60, 0.22, 100))
        if density >= 3 and bar_idx % 2 == 0:
            kick.append((q + 3.5, 60, 0.22, 102))

        # Tight gated snare + clap on 2 & 4 (+ occasional Channel-Seven ghost pickup on 3.75)
        for off in (1.0, 3.0):
            if density >= 1:
                snare.append((q + off, 60, 0.30, 124 if off == 1.0 else 118))
                perc.append((q + off, 39, 0.22, 112 if density >= 2 else 100))
        if density >= 3 and bar_idx % 2 == 1:
            snare.append((q + 3.75, 60, 0.16, 86))

        # Tight dark 16th-note club hats (open 909 on the '&', crisp low-passed 16ths)
        for s in range(16):
            t = q + s * 0.25
            if s % 4 == 2:
                perc.append((t, 46, 0.24, 98 if density >= 2 else 88))
            elif s % 2 == 0 or density >= 2:
                v = 70 if s % 4 == 0 else 50
                perc.append((t, 42, 0.08, v))

    def tom_roll(start_beat: float):
        """Channel-Seven dramatic descending DMX tom roll (beats +0.0, +0.25, +0.5, +1.0, +1.5)."""
        pat = [
            (0.00, 40, 108), (0.25, 41, 112), (0.50, 43, 116),
            (1.00, 47, 120), (1.25, 45, 114), (1.50, 44, 126),
        ]
        for off, p, v in pat:
            toms.append((start_beat + off, p, 0.28, v))

    def motor_bass(q: float, root: int, next_root: int | None = None,
                   bar_idx: int = 0, steps: int = 16, vel: int = 122, phryg_turn: bool = True):
        """Channel-Seven 16th-note relentless Motor Bass with octave jumps, 5th hits & Phrygian bII."""
        for j in range(min(steps, 16)):
            n = root
            # Channel-Seven's iconic rhythmic octave snaps: j in (3, 6, 9, 13)
            if j in (3, 6, 9, 13):
                n += 12
            elif j == 11 and bar_idx % 2 == 0:
                n += 7  # 5th punch
            elif phryg_turn and j == 14 and bar_idx % 2 == 1 and root in (R_Fs, R_E):
                n += 1  # Sinister Phrygian half-step (F# -> G)!
            elif next_root is not None and j == 15 and bar_idx % 2 == 1:
                n = next_root - 1 if abs((next_root - 1) - root) <= 5 else root
            # Velocity pocket: dip slightly on beat downbeat (kick punch!), slam on offbeats!
            if j % 4 == 0:
                v = vel - 16
            elif j % 4 == 2:
                v = min(127, vel + 4)
            elif j in (3, 6, 9, 13):
                v = vel
            else:
                v = vel - 10
            bass.append((q + j * 0.25, n, 0.18, max(72, v)))

    def cold_pendulum(q: float, root: int, bar_idx: int = 0, steps: int = 8, vel: int = 96, high: bool = False):
        """Channel-Seven's iconic cold metallic Phrygian pendulum: [F#, C#, F#, G, F#, C#, A, G]!"""
        shift = 12 if high else 0
        if root == R_F:
            # Dark chromatic Fm pendulum: [F, C, F, G, F, C, Ab, G]
            seq = (53, 60, 65, 67, 65, 60, 56, 55)
        elif root == R_Cs:
            # Sinister C# dominant pendulum: [C#, G#, C#, D, C#, G#, F, C#]
            seq = (49, 56, 61, 62, 61, 56, 53, 56)
        else:
            # Iconic Channel-Seven F# Phrygian pendulum over F#m / D / G / Em / Bm!
            seq = ((54, 61, 66, 67, 66, 61, 57, 55) if bar_idx % 2 == 0
                   else (54, 61, 66, 69, 67, 66, 61, 55))
        for j in range(min(steps, 8)):
            n = seq[j] + shift
            v = vel if j % 2 == 0 else vel - 14
            pend.append((q + j * 0.5, n, 0.24, v))

    # =========================================================================
    # ACT 1: COLD OPEN + CROSSFIRE GLITCH DROP + FIELD ATLAS (Bars 0..8, beats 0..36)
    # =========================================================================
    # Bar 0 (0..4 — Undertide Cold Open): The-Last-Broadcast / Channel-Seven ominous cold open!
    # Heavy low F# brass slab + deep bass pulse + cold metallic pendulum warning -> SILENCE 3.5..5.0!
    add_brass(0.0, R_Fs, dur=3.2, vel=112)
    for b in (0.0, 1.0, 2.0, 3.0):
        kick.append((b, 60, 0.34, 120))
        bass.append((b, R_Fs if b < 3.0 else R_G, 0.52, 122))
    for j, n in enumerate((54, 61, 66, 67, 66, 61, 55)):
        pend.append((j * 0.5, n, 0.30, 92))

    # Beat 5.0 (Frame 60 — CROSSFIRE GLITCH DROP!): Channel-Seven motor explodes straight in!
    perc.append((5.0, 49, 3.0, 118))
    kick.append((5.0, 60, 0.34, 127))
    snare.append((5.0, 60, 0.38, 126))
    perc.append((5.0, 39, 0.26, 116))
    add_brass(5.0, R_Fs, dur=3.2, vel=114)
    add_brass(8.0, R_G, dur=3.4, vel=106)
    for b in (6.0, 7.0, 8.0, 9.0, 10.0, 11.0):
        kick.append((b, 60, 0.28, 122))
    for b in (7.0, 9.0, 11.0):
        snare.append((b, 60, 0.30, 118))
        perc.append((b, 39, 0.22, 108))
    for s in range(24, 48):
        perc.append((s * 0.25, 46 if s % 4 == 2 else 42,
                     0.22 if s % 4 == 2 else 0.08,
                     92 if s % 4 == 2 else (68 if s % 4 == 0 else 48)))
    # Relentless 16th motor bass from beat 5..12 (F# -> G Phrygian menace!)
    for s in range(20, 48):
        root = R_Fs if s < 32 else R_G
        j = (s - 20) % 16
        n = root + (12 if j in (3, 6, 9, 13) else (7 if j == 11 else 0))
        bass.append((s * 0.25, n, 0.18, 124 if j % 4 == 2 else 110))

    # Bars 3..6 (12..28 — Field Atlas -> Ice Docks Approach): F#m -> D -> G -> F (Channel Seven!)
    # Cold Pendulum drives relentlessly (Lead SILENT!)
    act1_prog = [(R_Fs, R_D), (R_D, R_G), (R_G, R_F), (R_F, R_Fs)]
    for idx, (r, nr) in enumerate(act1_prog):
        bar = 3 + idx
        q = bar * 4.0
        is_fill = (bar == 6)
        if bar == 3:
            perc.append((q, 49, 2.8, 112))
        club_drums(q, idx, density=2, is_fill=is_fill)
        motor_bass(q, r, nr, bar_idx=idx, vel=122)
        add_brass(q, r, dur=2.6, vel=100)
        cold_pendulum(q, r, bar_idx=idx, vel=98)
        if is_fill:
            tom_roll(q + 2.0)

    # Bars 7..8 (28..36 — LAMPLIGHTER REVEAL & CARD!): F#m -> D — Cry Lead enters! (Pendulum SILENT)
    for idx, (r, nr) in enumerate([(R_Fs, R_D), (R_D, R_Fs)]):
        bar = 7 + idx
        q = bar * 4.0
        if bar == 7:
            perc.append((q, 49, 3.0, 120))
        club_drums(q, idx, density=3)
        motor_bass(q, r, nr, bar_idx=idx, vel=124)
        add_brass(q, r, dur=3.0, vel=108, rehit=True)

    # Channel-Seven Cry Lead Phrase A (dark snarling Phrygian — F#4 -> G4 -> F#4 -> C#4 -> E4 -> D4 -> C#4!)
    cry_a = [
        (28.0, 66, 1.35, 124), (29.5, 67, 0.45, 122), (30.0, 66, 0.90, 120), (31.0, 61, 0.90, 120),
        (32.5, 64, 0.45, 118), (33.0, 62, 0.90, 122), (34.0, 61, 1.65, 122),
    ]
    for n in cry_a:
        lead.append(n)

    # =========================================================================
    # ACT 2: WORKBENCH (INDUSTRIAL STOMP) + 4x RELOAD BREAKDOWN (Bars 9..13, beats 36..56)
    # =========================================================================
    # Bars 9..11 (36..48 — Workbench & Exploded View): Heavy mechanical stomp (F#m -> G -> Em)
    for idx, (r, nr) in enumerate([(R_Fs, R_G), (R_G, R_E), (R_E, R_Fs)]):
        bar = 9 + idx
        q = bar * 4.0
        if bar == 9:
            perc.append((q, 49, 2.8, 112))
        club_drums(q, idx, density=2)
        # Mechanical syncopated stomp bass
        stomp_pat = [
            (0.00, 0, 0.24, 120), (0.50, 0, 0.18, 108), (0.75, 12, 0.20, 124),
            (1.25, 0, 0.18, 110), (1.50, 7, 0.24, 118), (2.00, 0, 0.24, 120),
            (2.50, 12, 0.20, 124), (3.00, 0, 0.22, 114), (3.50, 7, 0.28, 120),
        ]
        for off, semi, d, v in stomp_pat:
            bass.append((q + off, r + semi, d, v))
        add_brass(q, r, dur=2.2, vel=98)
        if bar >= 10:
            cold_pendulum(q, r, bar_idx=idx, vel=96)

    # Bars 12..13 (48..56 — 4x Reload Flurry): Stripped bunker breakdown (F#m -> C#) so reloads cut through!
    for idx, r in enumerate([R_Fs, R_Cs]):
        bar = 12 + idx
        q = bar * 4.0
        kick.append((q, 60, 0.30, 116))
        kick.append((q + 2.0, 60, 0.30, 114))
        perc.append((q + 1.0, 37, 0.16, 96))
        if bar == 12:
            perc.append((q + 3.0, 37, 0.16, 96))
        bass.append((q, r, 1.5, 116))
        bass.append((q + 2.0, r, 1.5, 114))
        add_brass(q, r, dur=3.2, vel=100)
        if bar == 13:
            for off, v in ((0.0, 98), (0.5, 106), (1.0, 114), (1.5, 120)):
                snare.append((q + off, 60, 0.18, v))
            tom_roll(q + 2.0)

    # =========================================================================
    # ACT 3: DROP #1 — ICE DOCKS FIREFIGHT + VESPER LOOT (Bars 14..21, beats 56..88)
    # Channel-Seven Dark Progression: F#m -> D -> G -> F | F#m -> D -> [Loot:] G -> C#
    # =========================================================================
    act3_prog = [
        (R_Fs, R_D), (R_D, R_G), (R_G, R_F), (R_F, R_Fs),
        (R_Fs, R_D), (R_D, R_G),
        (R_G,  R_Cs), (R_Cs, R_Fs),  # Bars 20..21: Vesper Loot half-time!
    ]
    for idx, (r, nr) in enumerate(act3_prog):
        bar = 14 + idx
        q = bar * 4.0
        loot_zone = (bar >= 20)
        if bar in (14, 18):
            perc.append((q, 49, 3.2, 122))

        if not loot_zone:
            club_drums(q, idx, density=3)
            motor_bass(q, r, nr, bar_idx=idx, vel=125)
            add_brass(q, r, dur=2.8, vel=108, rehit=(idx % 2 == 0))
        else:
            is_fill = (bar == 21)
            kick.append((q, 60, 0.30, 116))
            if not is_fill:
                kick.append((q + 1.5, 60, 0.26, 108))
                snare.append((q + 2.0, 60, 0.34, 116))
                perc.append((q + 2.0, 39, 0.24, 104))
            else:
                tom_roll(q + 2.0)
            for s in range(0, 8 if is_fill else 16, 2):
                perc.append((q + s * 0.25, 46 if s % 4 == 2 else 42, 0.20, 84 if s % 4 == 2 else 60))
            bass.append((q, r, 1.4, 114))
            bass.append((q + 1.5, r + 12, 0.35, 112))
            bass.append((q + 2.0, r, 1.4, 114))
            add_brass(q, r, dur=3.2, vel=98)
            cold_pendulum(q, r, bar_idx=idx, vel=92)

    # Channel-Seven Cry Lead Theme (Bars 14..19, beats 56..80 — fierce, dark, snarling Phrygian!)
    cry_firefight = [
        # Bars 14..15 (F#m -> D): F#4 -> G4 -> F#4 -> C#4 | E4 -> D4 -> C#4
        (56.0, 66, 1.35, 124), (57.5, 67, 0.45, 122), (58.0, 66, 0.90, 122), (59.0, 61, 0.90, 120),
        (60.5, 64, 0.45, 120), (61.0, 62, 0.90, 122), (62.0, 61, 1.65, 122),
        # Bars 16..17 (G -> Fm): A4 -> G4 -> F#4 -> D4 | F4 -> Eb/C -> C4 -> G3 (wait: keep pure G/F!)
        (64.0, 67, 1.35, 126), (65.5, 66, 0.45, 122), (66.0, 62, 0.90, 122), (67.0, 59, 0.90, 120),
        (68.0, 65, 1.35, 126), (69.5, 60, 0.90, 122), (70.5, 56, 1.25, 120),  # Fm dark chromatic chill!
        # Bars 18..19 (F#m -> D): A4 -> G4 -> F#4 -> C#4 | D4 -> C#4 -> A3
        (72.0, 69, 1.35, 126), (73.5, 67, 0.45, 124), (74.0, 66, 0.85, 124), (75.0, 61, 0.95, 122),
        (76.5, 62, 0.45, 120), (77.0, 61, 0.85, 120), (78.0, 57, 1.65, 120),
    ]
    for n in cry_firefight:
        lead.append(n)

    # =========================================================================
    # ACT 4: SPINDLE WORKS PHRYGIAN CHASE -> KILN OX BOSS CARD (Bars 22..27, beats 88..112)
    # =========================================================================
    # Bars 22..25 (88..104): Relentless dark pursuit (F#m -> D -> G -> C#) — Cold Pendulum drives!
    chase_prog = [(R_Fs, R_D), (R_D, R_G), (R_G, R_Cs), (R_Cs, R_Fs)]
    for idx, (r, nr) in enumerate(chase_prog):
        bar = 22 + idx
        q = bar * 4.0
        is_fill = (bar == 25)
        if bar == 22:
            perc.append((q, 49, 3.0, 120))
        club_drums(q, idx, density=3, is_fill=is_fill)
        motor_bass(q, r, nr, bar_idx=idx, vel=125)
        add_brass(q, r, dur=2.8, vel=104 + idx * 4)
        cold_pendulum(q, r, bar_idx=idx, vel=100 + idx * 4)
        if is_fill:
            # Snare machine-gun 102..103 + descending tom drop 103..104 -> BOSS CARD!
            for off, v in ((2.0, 112), (2.25, 116), (2.5, 120), (2.75, 124)):
                snare.append((q + off, 60, 0.16, v))
            toms.append((q + 3.00, 43, 0.24, 122))
            toms.append((q + 3.25, 47, 0.24, 124))
            toms.append((q + 3.50, 45, 0.24, 126))
            toms.append((q + 3.75, 44, 0.24, 127))

    # Bars 26..27 (104..112 — KILN OX TARANTINO BOSS CARD!!): Monstrous F#m -> G Phrygian slabs!
    perc.append((104.0, 49, 3.6, 126))
    kick.append((104.0, 60, 0.38, 127))
    snare.append((104.0, 60, 0.42, 127))
    perc.append((104.0, 39, 0.28, 122))
    bass.append((104.0, R_Fs, 2.2, 127))
    add_brass(104.0, R_Fs, dur=3.5, vel=124)

    kick.append((106.5, 60, 0.34, 124))
    snare.append((106.5, 60, 0.38, 122))
    bass.append((106.5, R_G, 1.2, 124))

    kick.append((108.0, 60, 0.36, 126))
    snare.append((108.0, 60, 0.40, 124))
    bass.append((108.0, R_G, 1.8, 124))
    add_brass(108.0, R_G, dur=3.4, vel=120)
    tom_roll(110.0)

    # =========================================================================
    # ACT 5: AERIAL SPLIT & BUNKER BREAKDOWN -> BUILDUP (Bars 28..35, beats 112..144)
    # =========================================================================
    # Bar 28 (112..116): Aerial dive landing
    perc.append((112.0, 49, 3.2, 120))
    kick.append((112.0, 60, 0.34, 124))
    kick.append((114.0, 60, 0.30, 116))
    snare.append((114.0, 60, 0.36, 118))
    bass.append((112.0, R_Fs, 1.8, 120))
    bass.append((114.0, R_Fs, 1.8, 116))
    add_brass(112.0, R_Fs, dur=3.4, vel=106)

    # Bars 29..32 (116..132): Dark claustrophobic bunker pulse (F#m -> F#m -> Em -> G)
    for idx, r in enumerate([R_Fs, R_Fs, R_E, R_G]):
        bar = 29 + idx
        q = bar * 4.0
        kick.append((q, 60, 0.30, 112))
        kick.append((q + 2.0, 60, 0.30, 110))
        perc.append((q + 1.0, 37, 0.16, 90))
        perc.append((q + 3.0, 37, 0.16, 90))
        bass.append((q, r, 1.4, 112))
        bass.append((q + 2.0, r, 1.4, 108))
        add_brass(q, r, dur=3.4, vel=94)
        # Eerie Last-Broadcast / Channel-Seven sparse metallic pings
        pend.append((q + 0.5, 66 if r != R_G else 67, 0.32, 92))
        pend.append((q + 2.5, 61 if r != R_G else 62, 0.32, 84))

    # Bars 33..35 (132..144): Brutal buildup into Drop #2! (D -> G -> C#)
    for idx, (r, nr) in enumerate([(R_D, R_G), (R_G, R_Cs), (R_Cs, R_Fs)]):
        bar = 33 + idx
        q = bar * 4.0
        is_last = (bar == 35)
        club_drums(q, idx, density=2, is_fill=is_last)
        motor_bass(q, r, nr, bar_idx=idx, vel=120 + idx * 3)
        add_brass(q, r, dur=3.2, vel=102 + idx * 6)
        cold_pendulum(q, r, bar_idx=idx, vel=98 + idx * 5)
        if bar == 34:
            for i in range(8):
                snare.append((q + i * 0.5, 60, 0.18, 98 + i * 3))
        elif bar == 35:
            for i in range(8):
                snare.append((q + i * 0.25, 60, 0.16, 106 + i * 3))
            tom_roll(q + 2.0)

    # =========================================================================
    # ACT 6: DROP #2 — KILN OX BOSS DUEL & HORROR MONTAGE (Bars 36..45, beats 144..184)
    # Full Channel-Seven fury: F#m -> D -> G -> F | F#m -> D -> G -> C# | F#m -> G
    # =========================================================================
    climax_prog = [
        (R_Fs, R_D), (R_D, R_G), (R_G, R_F), (R_F, R_Fs),
        (R_Fs, R_D), (R_D, R_G), (R_G, R_Cs), (R_Cs, R_Fs),
        (R_Fs, R_G), (R_G, R_E),
    ]
    for idx, (r, nr) in enumerate(climax_prog):
        bar = 36 + idx
        q = bar * 4.0
        is_fill = (bar in (39, 43, 45))
        if bar in (36, 40, 44):
            perc.append((q, 49, 3.4, 124))
        club_drums(q, idx, density=3, is_fill=is_fill)
        motor_bass(q, r, nr, bar_idx=idx, vel=127)
        add_brass(q, r, dur=3.0, vel=112, rehit=(not is_fill and idx % 2 == 0))
        if is_fill:
            tom_roll(q + 2.0)

    # Fierce, dark, searing Channel-Seven Cry Lead Climax (Bars 36..45, beats 144..184!)
    cry_climax = [
        # Bars 36..37 (F#m -> D): Iconic Channel-Seven opening cry!
        (144.0, 66, 1.35, 126), (145.5, 67, 0.45, 124), (146.0, 66, 0.90, 124), (147.0, 61, 0.90, 122),
        (148.5, 64, 0.45, 122), (149.0, 62, 0.90, 124), (150.0, 61, 1.65, 124),
        # Bars 38..39 (G -> Fm): Dark chromatic drop!
        (152.0, 67, 1.35, 126), (153.5, 66, 0.45, 124), (154.0, 62, 0.90, 124), (155.0, 59, 0.90, 122),
        (156.0, 65, 1.35, 127), (157.5, 60, 0.90, 124), (158.5, 56, 1.25, 122),
        # Bars 40..41 (F#m -> D — Ox Charge #2 & Kill! Climbs up with furious urgency!)
        (160.0, 73, 1.35, 127), (161.5, 74, 0.45, 126), (162.0, 73, 0.90, 126), (163.0, 69, 0.90, 124),
        (164.0, 74, 1.35, 127), (165.5, 73, 0.45, 124), (166.0, 69, 0.90, 124), (167.0, 66, 0.90, 124),
        # Bars 42..43 (G -> C# — Kill shot peak!)
        (168.0, 71, 1.35, 127), (169.5, 69, 0.45, 124), (170.0, 67, 0.90, 124), (171.0, 62, 0.90, 122),
        (172.0, 68, 1.35, 127), (173.5, 65, 0.90, 124), (174.5, 61, 1.25, 124),
        # Bars 44..45 (F#m -> G — Horror Montage!)
        (176.0, 66, 1.35, 126), (177.5, 67, 0.45, 124), (178.0, 66, 0.90, 124), (179.0, 61, 0.90, 122),
        (180.0, 67, 1.35, 126), (181.5, 62, 0.90, 122), (182.5, 59, 1.25, 120),
    ]
    for n in cry_climax:
        lead.append(n)

    # =========================================================================
    # ACT 7: EAST FERRY HEARTBEAT -> UNDERTIDE SILENCE -> DEAD CURRENT FINALE
    # =========================================================================
    # Bars 46..49 (184..200): Urgent dark extraction countdown (Em -> Em -> G -> C#)
    for idx, r in enumerate([R_E, R_E, R_G, R_Cs]):
        bar = 46 + idx
        q = bar * 4.0
        if bar < 49:
            for off in (0.0, 0.5, 2.0, 2.5):
                kick.append((q + off, 60, 0.28, 118))
            perc.append((q + 1.0, 37, 0.16, 94))
            perc.append((q + 3.0, 37, 0.16, 94))
            bass.append((q, r, 1.5, 116))
            bass.append((q + 2.0, r, 1.5, 114))
            add_brass(q, r, dur=3.4, vel=100)
            cold_pendulum(q, r, bar_idx=idx, vel=96 + idx * 4)
        else:
            # Bar 49: Final heartbeat -> cuts dead for Undertide jaws!
            kick.append((q, 60, 0.30, 116))
            kick.append((q + 0.5, 60, 0.30, 110))
            bass.append((q, r, 2.0, 114))
            add_brass(q, r, dur=3.0, vel=102)

    # Bar 50 (200..204 — Undertide jaws close): TOTAL SILENCE!

    # Bars 51..54 (204..220 — DEAD CURRENT / PLAY THE DEMO): Final Channel-Seven fury!
    # F#m -> D -> G -> C#
    outro_prog = [(R_Fs, R_D), (R_D, R_G), (R_G, R_Cs), (R_Cs, R_Fs)]
    for idx, (r, nr) in enumerate(outro_prog):
        bar = 51 + idx
        q = bar * 4.0
        is_fill = (bar == 54)
        if bar == 51:
            perc.append((q, 49, 3.4, 124))
        club_drums(q, idx, density=3, is_fill=is_fill)
        motor_bass(q, r, nr, bar_idx=idx, vel=127)
        add_brass(q, r, dur=3.0, vel=114, rehit=(not is_fill and idx % 2 == 0))
        if is_fill:
            tom_roll(q + 2.0)

    cry_outro = [
        (204.0, 66, 1.35, 127), (205.5, 67, 0.45, 124), (206.0, 66, 0.90, 124), (207.0, 61, 0.90, 122),
        (208.0, 69, 1.35, 127), (209.5, 67, 0.45, 124), (210.0, 66, 0.90, 124), (211.0, 62, 0.90, 122),
        (212.0, 67, 1.35, 127), (213.5, 66, 0.45, 124), (214.0, 62, 0.90, 124), (215.0, 59, 0.90, 122),
        (216.0, 68, 1.35, 127), (217.5, 65, 0.90, 124), (218.5, 61, 1.25, 124),
    ]
    for n in cry_outro:
        lead.append(n)

    # Bar 55 (220..224): Monolithic F#m dark horror-brass finale decaying cleanly to 89.600s!
    perc.append((220.0, 49, 3.8, 126))
    kick.append((220.0, 60, 0.38, 127))
    snare.append((220.0, 60, 0.42, 127))
    perc.append((220.0, 39, 0.28, 120))
    bass.append((220.0, R_Fs, 3.6, 127))
    add_brass(220.0, R_Fs, dur=3.6, vel=122)
    lead.append((220.0, 54, 3.6, 126))  # Deep F#3 monolithic resolve!

    # Hygiene check: Pendulum and Cry Lead never overlap on the same bar
    pend_bars = {int(t // 4) for t, _, _, _ in pend}
    lead_bars = {int(t // 4) for t, _, _, _ in lead}
    overlap = pend_bars & lead_bars
    assert not overlap, f'Pendulum and Lead overlap on bars: {sorted(overlap)}'

    return {
        'kick': kick,
        'snare': snare,
        'perc': perc,
        'toms': toms,
        'bass': bass,
        'brass': brass,
        'pend': pend,
        'lead': lead,
    }


POINTEE_TAGS = {
    'Pointee',
    'AutomationTarget',
    'ModulationTarget',
    'ComplexProEnvelopeModulationTarget',
    'ComplexProFormantsModulationTarget',
    'FluxModulationTarget',
    'GrainSizeModulationTarget',
    'SampleOffsetModulationTarget',
    'TransientEnvelopeModulationTarget',
    'TranspositionModulationTarget',
    'VolumeModulationTarget',
}


def is_pointee_tag(tag: str) -> bool:
    return tag in POINTEE_TAGS or tag.startswith('ControllerTargets.') or tag.endswith('ModulationTarget')


def reindex_pointees(root: ET.Element) -> None:
    """Assign globally unique Pointee IDs (>= 1) across every target & Pointee,
    preserving MainTrack's mandatory Tempo and TimeSignature automation envelopes."""
    ls = root.find('LiveSet')
    mt = ls.find('./MainTrack')
    for sm in ls.iter('SignalModulations'):
        sm.clear()
    for t in ls.findall('./Tracks/*'):
        for ae in t.iter('AutomationEnvelopes'):
            env = ae.find('./Envelopes')
            if env is not None:
                env.clear()
        for al in t.iter('AutomationLanes'):
            lanes = al.find('./AutomationLanes')
            if lanes is not None:
                for lane in list(lanes):
                    set_val(lane, './SelectedDevice', '0')
                    set_val(lane, './SelectedEnvelope', '0')

    mt_tempo_at = mt.find('.//Mixer/Tempo/AutomationTarget')
    mt_ts_at = mt.find('.//Mixer/TimeSignature/AutomationTarget')
    old_tempo_id = mt_tempo_at.attrib['Id'] if mt_tempo_at is not None else None
    old_ts_id = mt_ts_at.attrib['Id'] if mt_ts_at is not None else None

    next_id = 1
    for el in root.iter():
        if is_pointee_tag(el.tag) and 'Id' in el.attrib:
            el.attrib['Id'] = str(next_id)
            next_id += 1

    new_tempo_id = mt_tempo_at.attrib['Id'] if mt_tempo_at is not None else None
    new_ts_id = mt_ts_at.attrib['Id'] if mt_ts_at is not None else None

    mt_envs = mt.find('./AutomationEnvelopes/Envelopes')
    if mt_envs is not None:
        for env in list(mt_envs):
            pid_el = env.find('./EnvelopeTarget/PointeeId')
            if pid_el is None:
                mt_envs.remove(env)
                continue
            old_val = pid_el.attrib.get('Value')
            if old_val == old_tempo_id and new_tempo_id is not None:
                pid_el.attrib['Value'] = new_tempo_id
                for fe in env.findall('.//FloatEvent'):
                    fe.attrib['Value'] = f'{BPM:.1f}'
            elif old_val == old_ts_id and new_ts_id is not None:
                pid_el.attrib['Value'] = new_ts_id
            else:
                mt_envs.remove(env)

    npid = ls.find('./NextPointeeId')
    if npid is not None:
        npid.attrib['Value'] = str(next_id)


def build_als() -> None:
    root = load_xml(TEMPLATE_ALS)
    ls = root.find('LiveSet')

    tracks_el = ls.find('./Tracks')
    midi_template = None
    dgd_template = None
    drum_branch_template = None
    clip_template = None
    return_tracks = []
    for t in list(tracks_el):
        if t.tag == 'ReturnTrack':
            return_tracks.append(t)
        elif t.tag == 'MidiTrack':
            nm = t.find('./Name/EffectiveName').attrib.get('Value', '')
            if nm == 'Coffee Leaf' and midi_template is None:
                midi_template = copy.deepcopy(t)
                clip_template = copy.deepcopy(
                    t.find('.//MainSequencer/ClipTimeable/ArrangerAutomation/Events/MidiClip')
                )
            if nm == 'Drums' and dgd_template is None:
                dgd_template = copy.deepcopy(t.find('.//DrumGroupDevice'))
                drum_branch_template = copy.deepcopy(dgd_template.find('./Branches/DrumBranch'))
    assert midi_template is not None and clip_template is not None
    assert dgd_template is not None and drum_branch_template is not None

    # Tempo = 150 BPM, Loop brace = 0..224 beats (89.600s exact)
    mt = ls.find('./MainTrack')
    set_val(mt, './/Tempo/Manual', f'{BPM:.1f}')
    tr = ls.find('./Transport')
    set_val(tr, './LoopOn', 'false')
    set_val(tr, './LoopStart', '0')
    set_val(tr, './LoopLength', f'{TOTAL_BEATS:.1f}')
    set_val(tr, './CurrentTime', '0')

    # Arrangement Locators synced to cut.tsv
    locs_el = ls.find('./Locators/Locators')
    locs_el.clear()
    for idx, (beat, label) in enumerate(LOCATORS):
        loc = ET.SubElement(locs_el, 'Locator', {'Id': str(idx)})
        ET.SubElement(loc, 'LomId', {'Value': '0'})
        ET.SubElement(loc, 'Time', {'Value': f'{beat:.6f}'})
        ET.SubElement(loc, 'Name', {'Value': label})
        ET.SubElement(loc, 'Annotation', {'Value': ''})
        ET.SubElement(loc, 'IsSongStart', {'Value': 'false'})

    # Master Bus: tight punchy glue -> gritty analog tape warmth -> dark sheen trim -> limiter
    master_devs = mt.find('./DeviceChain/DeviceChain/Devices')
    master_devs.clear()
    master_glue = load_device_preset('Devices/Audio Effects/Glue Compressor/Drum - Gentle Two Buss.adv')
    set_val(master_glue, './Threshold/Manual', '-11.0')
    set_val(master_glue, './Makeup/Manual', '1.8')
    set_val(master_glue, './DryWet/Manual', '0.55')
    master_sat = make_saturator(pre_db=3.0, dry_wet=0.45)
    master_dark = make_dark_filter(freq_hz=11800.0, res=0.10, drive=0.12)
    master_lim = load_device_preset('Devices/Audio Effects/Limiter/Push.adv')
    set_val(master_lim, './Gain/Manual', '0.0')
    set_val(master_lim, './Ceiling/Manual', '-0.5')
    for idx, dev in enumerate([master_glue, master_sat, master_dark, master_lim]):
        dev.attrib['Id'] = str(idx)
        master_devs.append(dev)

    # Return Tracks: A-Dark Bunker Reverb (low-passed at 580 Hz), B-Dark Dotted-8th Delay (920 Hz)
    if len(return_tracks) >= 1:
        r_devs = return_tracks[0].find('./DeviceChain/DeviceChain/Devices')
        r_devs.clear()
        rev = make_dark_reverb(decay_ms=1150.0, room_size=78.0, mix_direct=0.0, mix_wet=0.72)
        rev.attrib['Id'] = '0'
        r_devs.append(rev)
        set_val(return_tracks[0], './DeviceChain/Mixer/Volume/Manual', f'{db(-8.5):.6f}')
    if len(return_tracks) >= 2:
        d_devs = return_tracks[1].find('./DeviceChain/DeviceChain/Devices')
        d_devs.clear()
        dly = make_return_delay()
        dly.attrib['Id'] = '0'
        d_devs.append(dly)
        set_val(return_tracks[1], './DeviceChain/Mixer/Volume/Manual', f'{db(-10.0):.6f}')

    music_notes = compose_tracks()

    LD_KIT = 'Racks/Drum Racks/Drum Machines/LD Core Kit.adg'
    DMX_KIT = 'Racks/Drum Racks/Drum Machines/DMX Core Kit.adg'
    K909_KIT = 'Racks/Drum Racks/Drum Machines/909 Core Kit.adg'

    kick_glue = load_device_preset('Devices/Audio Effects/Glue Compressor/Drum - Full Parallel.adv')
    set_val(kick_glue, './Threshold/Manual', '-15.0')
    set_val(kick_glue, './Makeup/Manual', '2.5')
    set_val(kick_glue, './DryWet/Manual', '0.45')

    perc_rack = make_drum_rack(dgd_template, drum_branch_template, [
        (37, 'Rim LD',        LD_KIT,   37, db(-2.5), -0.20),
        (39, 'Clap LD',       LD_KIT,   39, db(-1.5),  0.08),
        (42, 'Hat Closed LD', LD_KIT,   42, db(-8.0),  0.18),
        (46, 'Hat Open 909',  K909_KIT, 46, db(-6.5), -0.18),
        (49, 'Crash LD',      LD_KIT,   49, db(-6.5),  0.12),
    ])

    tom_rack = make_drum_rack(dgd_template, drum_branch_template, [
        (40, 'Tom DMX Hi 3',  DMX_KIT, 40, db(-1.5),  0.46),
        (41, 'Tom DMX Hi 2',  DMX_KIT, 41, db(-1.5),  0.28),
        (43, 'Tom DMX Hi 1',  DMX_KIT, 43, db(-1.0),  0.08),
        (47, 'Tom DMX Lo 1',  DMX_KIT, 47, db(-0.5), -0.14),
        (45, 'Tom DMX Lo 2',  DMX_KIT, 45, db(0.0),  -0.34),
        (44, 'Tom DMX Lo 3',  DMX_KIT, 44, db(0.5),  -0.50),
    ])

    # Channel-Seven inspired dark, gritty, heavy Drift instruments!
    motor_bass_drift = make_drift('Devices/Instruments/Drift/Bass/Vintage Chorus Bass.adv', {
        'Global_VoiceMode': 1,          # MONO dead-center punch!
        'Global_Glide': 0.0,
        'Oscillator1_Type': 4,          # Aggressive sawtooth
        'Oscillator2_Type': 3,          # Heavy sub square
        'Oscillator1_Transpose': 0,
        'Oscillator2_Transpose': -1,    # Built-in sub fundamental (34..61 Hz!)
        'Oscillator2_Detune': 0.02,
        'Filter_Frequency': 105.0,      # Dark resonant growl
        'Filter_Resonance': 0.44,
        'Filter_ModAmount1': 0.56,      # Punchy 16th-note motor snap!
        'Filter_HiPassFrequency': 30.0,
        'Envelope1_Attack': 0.001,
        'Envelope1_Decay': 0.24,
        'Envelope1_Sustain': 0.30,
        'Envelope1_Release': 0.06,      # Ultra-tight 16th motor!
        'Envelope2_Attack': 0.001,
        'Envelope2_Decay': 0.16,
        'Envelope2_Sustain': 0.08,
        'Envelope2_Release': 0.06,
        'Global_Volume': 0.46,
    })

    horror_brass_drift = make_drift('Devices/Instruments/Drift/Brass/Vanguard Brass.adv', {
        'Global_VoiceMode': 0,          # Poly (4 voices)
        'Global_VoiceCount': 4,
        'Oscillator1_Type': 4,          # Fat detuned dark analog brass
        'Oscillator2_Type': 4,
        'Oscillator1_Transpose': 0,
        'Oscillator2_Transpose': 0,
        'Oscillator2_Detune': 0.065,    # Menacing Channel-Seven detune!
        'Global_DriftDepth': 0.14,
        'Filter_Frequency': 340.0,      # Heavy dark brass body (ZERO airy cloud!)
        'Filter_Resonance': 0.26,
        'Filter_ModAmount1': 0.38,      # Snappy horror-horn bite!
        'Filter_HiPassFrequency': 145.0,
        'Envelope1_Attack': 0.025,
        'Envelope1_Decay': 1.40,
        'Envelope1_Sustain': 0.48,
        'Envelope1_Release': 0.28,
        'Envelope2_Attack': 0.035,
        'Envelope2_Decay': 0.90,
        'Envelope2_Sustain': 0.22,
        'Envelope2_Release': 0.24,
        'Global_Volume': 0.36,
    })

    cold_pendulum_drift = make_drift('Devices/Instruments/Drift/Plucked/FM Four Pluck.adv', {
        'Global_VoiceMode': 0,          # Poly (4 voices)
        'Global_VoiceCount': 4,
        'Oscillator1_Transpose': 0,
        'Oscillator2_Transpose': 0,
        'Oscillator2_Detune': 0.02,
        'Filter_Frequency': 380.0,      # Cold dark metallic bite
        'Filter_Resonance': 0.36,
        'Filter_ModAmount1': 0.50,
        'Filter_HiPassFrequency': 260.0,
        'Envelope1_Attack': 0.001,
        'Envelope1_Decay': 0.34,
        'Envelope1_Sustain': 0.0,
        'Envelope1_Release': 0.14,      # Crisp cold FM/glass decay, zero smear!
        'Envelope2_Attack': 0.001,
        'Envelope2_Decay': 0.22,
        'Envelope2_Sustain': 0.0,
        'Envelope2_Release': 0.12,
        'Global_Volume': 0.36,
    })

    cry_lead_drift = make_drift('Devices/Instruments/Drift/Synth Lead/Euphoria Lead.adv', {
        'Global_VoiceMode': 1,          # MONO searing portamento lead!
        'Global_Glide': 0.06,           # Channel-Seven crying pitch slide!
        'Oscillator1_Type': 4,          # Aggressive sawtooth
        'Oscillator2_Type': 3,          # Gritty square/rect
        'Oscillator1_Transpose': 0,
        'Oscillator2_Transpose': 0,
        'Oscillator2_Detune': 0.08,     # Thick snarling unison!
        'Global_DriftDepth': 0.12,
        'Filter_Frequency': 720.0,      # Throaty dark snarl, zero bright fluteiness
        'Filter_Resonance': 0.36,
        'Filter_ModAmount1': 0.38,
        'Filter_HiPassFrequency': 185.0,
        'Envelope1_Attack': 0.008,
        'Envelope1_Decay': 0.45,
        'Envelope1_Sustain': 0.72,
        'Envelope1_Release': 0.18,
        'Envelope2_Attack': 0.006,
        'Envelope2_Decay': 0.28,
        'Envelope2_Sustain': 0.36,
        'Envelope2_Release': 0.16,
        'Global_Volume': 0.38,
    })

    # Heavy, pumped, dark Dead Current club mix
    track_specs = [
        ('kick',  '01 Kick (DMX)',            14, db(-1.5),  0.00, 0.00, 0.00, [
            load_drum_simpler_from_kit(DMX_KIT, 36, -5.0),
            make_saturator(pre_db=5.5, dry_wet=0.60),
            kick_glue,
        ]),
        ('snare', '02 Snare (LD)',            14, db(-2.5), -0.02, 0.08, 0.00, [
            load_drum_simpler_from_kit(LD_KIT, 38, -5.0),
            make_saturator(pre_db=5.5, dry_wet=0.55),
            make_dark_reverb(decay_ms=520.0, room_size=62.0, mix_direct=1.0, mix_wet=0.22),
        ]),
        ('perc',  '03 Hats & Clap (909/LD)',  15, db(-7.2),  0.00, 0.04, 0.00, [
            perc_rack,
            make_dark_filter(freq_hz=6200.0, res=0.14, drive=0.20),
        ]),
        ('toms',  '04 80s Toms (DMX)',        16, db(-4.2),  0.00, 0.10, 0.00, [
            tom_rack,
            make_saturator(pre_db=4.0, dry_wet=0.45),
            make_dark_reverb(decay_ms=680.0, room_size=70.0, mix_direct=1.0, mix_wet=0.24),
        ]),
        ('bass',  '05 Motor Bass (Drift)',    25, db(-3.5),  0.00, 0.00, 0.00, [
            motor_bass_drift,
            make_saturator(pre_db=7.5, dry_wet=0.65),
            make_dark_filter(freq_hz=2000.0, res=0.14, drive=0.24),
            make_sidechain_pump(0.38),
        ]),
        ('brass', '06 Horror Brass (Drift)',  58, db(-8.5),  0.00, 0.14, 0.00, [
            horror_brass_drift,
            make_saturator(pre_db=5.0, dry_wet=0.55),
            make_dark_filter(freq_hz=1850.0, res=0.14, drive=0.20),
            make_sidechain_pump(0.45),
        ]),
        ('pend',  '07 Cold Pendulum (Drift)', 42, db(-6.8),  0.04, 0.12, 0.16, [
            cold_pendulum_drift,
            make_saturator(pre_db=4.5, dry_wet=0.45),
            make_dark_filter(freq_hz=3200.0, res=0.16, drive=0.18),
        ]),
        ('lead',  '08 Cry Lead (Drift)',      60, db(-4.2), -0.03, 0.14, 0.14, [
            cry_lead_drift,
            make_saturator(pre_db=7.0, dry_wet=0.62),
            make_chorus('Devices/Audio Effects/Chorus-Ensemble/Ensemble Deep.adv', 0.16),
            make_dark_filter(freq_hz=3200.0, res=0.16, drive=0.22),
        ]),
    ]

    tracks_el.clear()
    for t_idx, (key, name, color, vol, pan, send_a, send_b, devices) in enumerate(track_specs):
        t = copy.deepcopy(midi_template)
        t.attrib['Id'] = str(t_idx + 1)
        set_val(t, './Color', color)
        set_val(t, './Name/EffectiveName', name)
        set_val(t, './Name/UserName', name)
        set_val(t, './Name/MemorizedFirstClipName', name)
        set_val(t, './DeviceChain/Mixer/Speaker/Manual', 'true')
        set_val(t, './DeviceChain/Mixer/SoloSink', 'false')
        set_val(t, './DeviceChain/Mixer/Volume/Manual', f'{vol:.6f}')
        set_val(t, './DeviceChain/Mixer/Pan/Manual', f'{pan:.6f}')
        sends = t.findall('./DeviceChain/Mixer/Sends/TrackSendHolder')
        if len(sends) >= 1:
            set_val(sends[0], './Send/Manual', f'{max(0.0003162277571, send_a):.6f}')
        if len(sends) >= 2:
            set_val(sends[1], './Send/Manual', f'{max(0.0003162277571, send_b):.6f}')

        for cs in t.findall('.//ClipSlotList/ClipSlot/ClipSlot/Value'):
            cs.clear()
        tlanes = t.find('./TakeLanes/TakeLanes')
        if tlanes is not None:
            tlanes.clear()
        alanes = t.find('./AutomationEnvelopes/Envelopes')
        if alanes is not None:
            alanes.clear()

        devs_el = t.find('./DeviceChain/DeviceChain/Devices')
        devs_el.clear()
        for d_idx, dev in enumerate(devices):
            dev.attrib['Id'] = str(d_idx)
            devs_el.append(dev)

        events_el = t.find('.//MainSequencer/ClipTimeable/ArrangerAutomation/Events')
        events_el.clear()
        clip = make_midi_clip(clip_template, 0, 0.0, TOTAL_BEATS, name, color, music_notes[key])
        events_el.append(clip)
        tracks_el.append(t)

    for r_idx, rt in enumerate(return_tracks):
        rt.attrib['Id'] = str(len(track_specs) + r_idx + 1)
        tracks_el.append(rt)

    # Keep valid MainWindow view enum (0 = Arrangement in Live 12)
    set_val(ls, './SelectedDocumentViewInMainWindow', '0')
    reindex_pointees(root)

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    xml_bytes = b'<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(root, encoding='utf-8')
    with gzip.open(OUT_ALS, 'wb') as f:
        f.write(xml_bytes)

    total_notes = sum(len(v) for v in music_notes.values())
    print(f'Wrote {OUT_ALS} ({OUT_ALS.stat().st_size:,} bytes)')
    print(f'{len(track_specs)} MIDI tracks + {len(return_tracks)} returns | {BPM:.0f} BPM | {BARS} bars ({TOTAL_BEATS:.0f} beats = {TOTAL_BEATS * 60 / BPM:.3f}s) | {total_notes} MIDI notes | {len(LOCATORS)} locators')


if __name__ == '__main__':
    build_als()
