"""Offline review gates. The public checkout needs only the scripts and pilots."""
import io
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
from unittest.mock import patch
import shutil
import wave
import unittest

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'tools'))
import dialogue
import voice_book
import voice_review
import voice_selection
import voice_imports
import voices


class Production(unittest.TestCase):
    def test_script_and_pilot_coverage(self):
        lines = voice_book.book()
        self.assertEqual(len(lines), 411)
        self.assertEqual(len({r['id'] for r in lines}), len(lines))
        self.assertLessEqual({r['scene'] for r in lines}, set(voice_book.DIRECTIONS))
        self.assertFalse(any('id' in a for a in dialogue.cast))
        self.assertTrue(all(a['voice'].startswith('Dead Current / ') for a in dialogue.cast))
        self.assertEqual([r['pilot'] for r in lines if r['pilot'] is not None], list(range(33)))
        self.assertEqual(len(dialogue.unpack()), 33)
        self.assertEqual(len(set(a['voice'] for a in dialogue.cast)), 11)
        header = (root/'src/game.hpp').read_text()
        enum = header.split('enum class Bark : uint8_t {',1)[1].split('};',1)[0]
        self.assertEqual([s.strip() for s in enum.split(',')], ['None',*voice_book.CALLS,'Count'])
        for i, role in enumerate(voice_book.KEYS):
            rows = [r for r in lines if r['role'] == i]
            self.assertEqual(len(rows), 5 if i == 0 else 31 if i < 5 else 47)
            self.assertEqual(rows[0]['words'], 'I heard something.')
            self.assertEqual([row['cue'] for row in rows[3:5]], ['Grab','Taken'])
            self.assertEqual([voice_book.command(r) for r in rows], [0,0,0,*range(1,len(rows)-2)])
            for r in rows[3:]:
                tone = (2 if r['cue'] in ('Grab','Taken','Wound','Bitten') else 0 if r['cue']=='Steps' else 1)
                self.assertEqual(voice_review.projection(r),tone)
            self.assertEqual([voice_review.projection({**r, 'pilot':True}) for r in rows[:3]], [0,1,2])
            if i:
                self.assertEqual({r['scene'] for r in rows if r['scene'] in ('rasp','canker','venin','halo')},
                                 {'rasp','canker','venin','halo'})
                self.assertEqual({r['cue'] for r in rows[16:25]},
                    set('Operator Listener Hart Porter Bell Moth Collector Negative Kiln'.split()))
            self.assertEqual(sum(r['scene']=='call' for r in rows),10 if i>=5 else 0)
            self.assertEqual(sum(r['scene']=='answer' for r in rows),3 if i>=5 else 0)
            for row in rows:
                self.assertTrue(row['id'].startswith(role+'-'))
                self.assertNotRegex(row['words'],r'[\[\]]')
                self.assertRegex(json.loads(row['body'])['text'],r'^\[')
                self.assertEqual(row['role'],i)

    def test_game_monitor(self):
        if not ROOM:
            self.skipTest('Supply the compiled voice-room executable to check stereo audio')
        pcm = dialogue.unpack()
        source = bytearray()
        for idx, clip in enumerate(pcm):
            source.extend(struct.pack('=HHI',idx//3,idx%3,len(clip)//2))
            source.extend(clip)
        out = io.BytesIO(subprocess.check_output([ROOM, ASSETS],input=source))
        for clip in pcm:
            size = (len(clip)+21600)*4
            raw = out.read(size)
            self.assertEqual(len(raw),size)
            a = dialogue.samples(raw)
            self.assertLess(max(map(abs,a)),32767)
            self.assertGreater(sum(x*x for x in a[1::2]),1.25*sum(x*x for x in a[::2]))
        self.assertFalse(out.read(1))
        for damage in [source[:3],struct.pack('=HHI',11,0,4000),struct.pack('=HHI',0,3,4000),
                       struct.pack('=HHI',0,0,9999999),source[:43]]:
            bad = subprocess.run([ROOM, ASSETS], input=damage,stdout=subprocess.PIPE)
            self.assertNotEqual(bad.returncode,0)
            self.assertEqual(bad.stdout,b'')

    def test_swallowed(self):
        if not ROOM:
            self.skipTest('Requires voice-room')
        pcm=dialogue.unpack()[2]
        source=struct.pack('=HHI',0,2,len(pcm)//2)+pcm
        clips=[]
        for mode in ('--inside','--outside'):
            data=subprocess.check_output([ROOM,ASSETS,mode],input=source)
            self.assertEqual(len(data),(len(pcm)+21600)*4)
            samples=dialogue.samples(data)
            balance=sum(x*x for x in samples[1::2])/sum(x*x for x in samples[::2])
            if mode=='--inside':
                self.assertTrue(.78<balance<1.15)
            else:
                self.assertTrue(2.5<balance<4.5)
            clips.append(samples)
        self.assertNotEqual(clips[0],clips[1])
        self.assertEqual(len(voice_book.MOUTH),len(voice_book.KEYS))
        for i,_ in enumerate(voice_book.KEYS):
            self.assertEqual(sum(voice_book.swallowed(t) for t in voice_book.book() if t['role']==i),2)

    def test_import(self):
        # Both actual silence and stereo channels that cancel on downmix fail.
        with self.assertRaises(ValueError):
            voice_imports.pcm(dialogue.wav(b'\0'*24000,24000))
        stream=io.BytesIO()
        with wave.open(stream,'wb') as f:
            f.setparams((2,2,24000,0,'NONE','NONE'))
            left=(1903).to_bytes(2,'little',signed=True)
            right=(-1903).to_bytes(2,'little',signed=True)
            f.writeframes((left+right+right+left)*6000)
        with self.assertRaises(ValueError):
            voice_imports.pcm(stream.getvalue())
        for rate,channels,size in [(24000,1,2),(44100,2,3),(48000,2,2)]:
            stream=io.BytesIO()
            with wave.open(stream,'wb') as f:
                f.setparams((channels,size,rate,0,'NONE','NONE'))
                f.writeframes(b''.join(((1800 if i%80<40 else -1800)<<(8*(size-2))).to_bytes(
                    size,'little',signed=True)*channels for i in range(rate//2)))
            self.assertEqual(len(voice_imports.pcm(stream.getvalue())),24000)
        for attrs in [dict(slug='../bad'),dict(beat=1),dict(mouth=True)]:
            with self.assertRaises(ValueError):
                voice_imports.describe('lamp','lost','Clear.',b'',**attrs)

    def test_library(self):
        if not ROOM or not shutil.which('lame'):
            self.skipTest('Needs native voice targets and LAME for independent WAV import')
        room=Path(ROOM).resolve()
        encoder=room.parent/'voice-encode'
        if not encoder.exists():
            self.skipTest('Build voice-encode first')
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)
            masters=folder/'masters'
            dest=folder/'review'
            masters.mkdir()
            (dest/'audio').mkdir(parents=True)
            deck=dict(edition='test',takes=[],scenes={k:v[1] for k,v in voice_book.DIRECTIONS.items()},
                      actors=[dict(key=k,**{f:a[f] for f in ('name','voice','role')})
                              for k,a in zip(voice_book.KEYS,dialogue.cast)])
            (folder/'catalogue.json').write_text(json.dumps(deck))
            def library():
                return voices.Library(folder,room.parent)
            wav=dialogue.wav(dialogue.unpack()[2],24000)
            with patch.object(dialogue,'folder',folder),patch.multiple(voice_review,
                    MASTERS=masters, DEST=dest, ROOM=room, MONITOR=folder/'voice-monitor'):
                lib=library()
                key=lib.add(wav,role='wire',scene='terror',words='Test one',slug='independent',mouth=True)
                with self.assertRaises(ValueError):
                    lib.add(wav,role='wire',scene='terror',words='Test two',slug='independent',mouth=True)
                self.assertEqual(len(list(voice_imports.imports(folder/'imports'))),1)
                lib=library()
                self.assertTrue(lib.takes[key]['inside'] and lib.takes[key]['outside'])
                result=lib.bake(1)
                self.assertEqual(result['active'],1)
                self.assertEqual(result['entries'][0]['offset'],voices.HEADER.size+voices.RECORD.size)
                raw=(lib.directory/voices.BANK).read_bytes()
                self.assertEqual(voices.HEADER.unpack_from(raw)[:2],(b'DCV3',1))
                backup=dict(format=voice_selection.FORMAT,edition=lib.deck['edition'],
                            decisions=[dict(id=key,hash=lib.takes[key]['hash'],verdict='approved',note='')])
                lib.state['mode']='approved'
                self.assertEqual(lib.bake(1)['active'],0)
                lib.apply(backup)
                self.assertEqual(lib.bake(1)['active'],1)
                self.assertEqual((lib.directory/voices.BANK).read_bytes(),raw)
                lib.disable([key],True)
                self.assertEqual(lib.bake(1)['active'],0)
                lib=library()
                self.assertEqual(lib.why(lib.takes[key]),'disabled')
                with self.assertRaises(ValueError):
                    lib.disable([key,'unknown-id'],False)
                lib.disable([key],False)
                self.assertEqual(lib.bake(1)['active'],1)
                backup['decisions'][0]['verdict']='ditched'
                lib.apply(backup)
                lib.state['mode']='development'
                self.assertEqual(lib.bake(1)['active'],0)
                self.assertEqual((folder/'imports'/(key+'.wav')).read_bytes(),wav)

    def test_handoff(self):
        # Use three existing takes in a disposable directory. No fake decisions
        # should ever enter the private deck or masquerade as someone's review.
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            lines = voice_book.book(['wire'])[:3]
            deck = dict(edition='unit-test',actors=[dict(key='wire',voice='Unit courier',name='Wire Runner',role='Black seal')],
                        scenes={k:x[1] for k,x in voice_book.DIRECTIONS.items()},takes=[])
            answers = dict(format=voice_selection.FORMAT,edition=deck['edition'],decisions=[])
            for r,pcm,verdict in zip(lines, dialogue.unpack(), ['approved','ditched','pending']):
                key = r['id']
                digest = voice_review.performance_hash(key,'Unit courier',r['words'],pcm)
                deck['takes'].append(dict(id=key,role=0,scene=r['scene'],words=r['words'],pilot=True,
                                          direction='test',hash=digest))
                answers['decisions'].append(dict(id=key,hash=digest,note='=test',verdict=verdict))
                (d/(key+'.wav')).write_bytes(dialogue.wav(pcm,24000))
            (d/'catalogue.json').write_text(json.dumps(deck))
            backup = d/'export.json'
            backup.write_text(json.dumps(answers))
            out,counts = voice_selection.stage(backup,d,d)
            self.assertEqual(counts,dict(approved=1,ditched=1,pending=1))
            masters = list(out.rglob('*.wav'))
            self.assertEqual(len(masters),1)
            self.assertEqual(masters[0].read_bytes(),(d/'wire-heard-00.wav').read_bytes())
            self.assertIn('wire-contact-00',(out/'retakes.csv').read_text())
            self.assertIn("'=test",(out/'retakes.csv').read_text())
            self.assertIn('wire-terror-00',(out/'pending.csv').read_text())
            self.assertEqual(len(json.loads((out/'approved.json').read_bytes())['takes']),1)
            with self.assertRaises(FileExistsError):
                voice_selection.stage(backup,d,d)
            for invalid in [dict(hash='changed'),dict(id='../outside'),dict(verdict='yes'),dict(note=[])]:
                copy = json.loads(backup.read_bytes())
                copy['decisions'][1].update(invalid)
                with self.assertRaises(ValueError):
                    voice_selection.check(copy,deck)
            answers['decisions'][1]['verdict']='approved'
            backup.write_text(json.dumps(answers))
            (d/'wire-contact-00.wav').write_bytes((d/'wire-terror-00.wav').read_bytes())
            with self.assertRaises(ValueError):
                voice_selection.stage(backup,d,d)
            self.assertEqual(list((d/'selections').iterdir()),[out])


ROOM = None
ASSETS = str(root/'assets')+'/'
if __name__ == '__main__':
    if len(sys.argv)>1 and not sys.argv[1].startswith('-'):
        ROOM = sys.argv.pop(1)
        rendered=Path(ROOM).resolve().parent/'assets'
        if (rendered/'soundbank.dcb').is_file():
            ASSETS=str(rendered)+'/'
    unittest.main()
