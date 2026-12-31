"""Verify the optional two-seat response path on installed and authored floors."""
from argparse import ArgumentParser
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tests.host.retail_neutral_chain_smoke import rows
from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


IMPACTS = ("borg-sparks:", "borg-flash:")


def trace(log, *, effects=True):
    kinds = ("borg-close:", "borg-slash:", "borg-close-probe:", "borg-melee-hit:", "borg-reaction:", "borg-ko-force:")
    if effects:
        kinds += IMPACTS
    return [line for line in log.splitlines() if any(k in line for k in kinds)]


def sparks(log, actor="0"):
    # The scripted restart interrupts the first spray and swaps the attacker.
    assert "borg-flash:" not in log
    contacts = [r for r in rows(log, "close-probe", actor) if r["projected"]=="1"]
    active = rows(log, "sparks", actor)
    assert len(contacts)==2 and len(active)==40
    for index, contact in enumerate(contacts):
        group = active[20*index:20*(index+1)]
        birth = int(contact["tick"])+1
        assert birth==(30,53)[index]
        assert [(int(r["tick"]),int(r["age"])) for r in group]==[(birth+i,i) for i in range(20)]
        assert all(r["point"]==contact["point"] and r["round"]==contact["round"]==actor
                   and r["record"]==str(2+int(actor)) and r["waves"]==("10,8","9,9")[index] for r in group)
        assert group[0]["first"]==contact["point"]!=group[1]["first"]
        assert [int(r["live"]) for r in group[:6]]==[10-index]*5+[18]
        assert [float(r["alpha"]) for r in group[12:17]]==[1,.8,.6,.4,.2]
        assert int(group[16]["live"])==8+index


def hand_flashes(log):
    assert "borg-sparks:" not in log
    assert [(r["tick"],r["visual"],r["sound"]) for r in rows(log,"melee-hit")]==[
        ("30","2","0"),("53","4","0")]
    contacts = rows(log,"close-probe")
    flashes = rows(log,"flash")
    assert len(contacts)==2 and len(flashes)==60
    for selector, contact in zip(("2","4"),contacts,strict=True):
        assert contact["projected"]=="0"
        for record, duration in (("144",7),("145",10),("146",13)):
            layer = [r for r in flashes if r["selector"]==selector and r["record"]==record]
            assert len(layer)==duration
            for i, r in enumerate(layer):
                assert r["point"]==contact["point"] and int(r["age"])==i
                assert int(r["tick"])==int(contact["tick"])+1+i
            if record=="146":
                assert [float(r["alpha"]) for r in layer]==[0]*3+[1]*6+[.8,.6,.4,.2]
                assert [float(layer[i]["scale"]) for i in (0,2,3,12)]==[0,0,1,1.45]


def sound_events(log, actor="0"):
    return [(r["round"],int(r["tick"]),int(r["object"]),int(r["value"]),r["recipient"])
            for r in rows(log,"api",actor) if r["event"]=="neutral-contact-sound"]


def motion_events(log, actor="0"):
    return [(int(r["tick"]),int(r["frame"]),int(r["value"]))
            for r in rows(log,"api",actor) if r["event"]=="motion-sound"]


def exercise(native, picker, opengl):
    def play(args, cwd, *, frames=200, restart=False, capture=None, frame=60, refuse=False, audio=False):
        cmd = [*args, "--demo-package-battle", "--exercise-neutral-chain", "--trace-package-battle",
               "--size", "960", "720", "--frames", str(frames)]
        if not audio:
            cmd.append("--no-audio")
        if not restart:
            cmd.append("--continuous-battle-demo")
        if capture:
            cmd += ["--benchmark-battle", "--capture-frame", str(frame), "--screenshot", str(capture)]
        else:
            cmd.append("--headless")
        result = run(cmd, cwd=cwd, capture_output=True, text=True, timeout=70)
        log = result.stderr+result.stdout
        if refuse:
            assert result.returncode and "borg-melee-hit:" not in log, log[-800:]
            return
        assert result.returncode==0 and "borg-reaction-refused:" not in log, log[-1300:]
        if capture:
            assert "backend=opengl" in log and capture.read_bytes().startswith(b"P6\n960 720\n255\n")
        return log

    def verify(log, initial, effects):
        hits=rows(log, "melee-hit")
        assert "shots=0 hits=4 reactions=4" in log
        # At 58/150 HP the fourth projected HP lookup reaches the .98
        # cell; 88/180 still selects 1.0. Both start from row power 40.
        final = 10 if initial==180 else 9
        assert [(int(r["tick"]),int(r["token"]),int(r["amount"]),int(r["tier"])) for r in hits] == [
            (29,1,40,1),(30,2,32,2),(52,3,20,3),(53,4,final,4)], hits
        assert [int(r["hp"]) for r in hits]==[initial-d for d in (40,72,92,92+final)]
        assert [(r["visual"],r["sound"]) for r in hits]==[("1","0"),("255","255")]*2
        if effects:
            sparks(log)
        else:
            assert not any(k in log for k in IMPACTS)
        assert all(r["refused"]=="0" for r in rows(log, "close-probe"))
        reactions = {int(r["tick"]):r for r in rows(log, "reaction", "1")}
        assert reactions[29]["program"]=="128:0" and reactions[30]["program"]=="128:5"
        assert [int(reactions[i]["rank"]) for i in range(30,35)]==[4,3,2,1,0]
        assert [float(reactions[i]["clock"]) for i in range(30,35)]==[0,.03,.06,.09,1.09]
        assert reactions[52]["program"]=="128:0" and reactions[53]["program"].startswith("129:")
        assert float(reactions[61]["xyz"].split(",")[1])>145
        assert reactions[113]["landing"]=="0" and reactions[114]["landing"]=="1"
        assert reactions[152]["protection"]=="60.00"
        assert reactions[179]["idle"]=="1" and reactions[179]["protection"]=="0.00" and 180 not in reactions
        print("HP", initial, "->", initial-92-final, "flight", reactions[53]["program"], "land 113, idle 179")

    with TemporaryDirectory() as tmp:
        root=Path(tmp)/"content"
        prepare(root)
        stage=prepare_stage(root)
        with (stage/"stage.manifest").open("a",encoding="ascii") as out:
            out.write("spawn=attacker|-80|0|400\nspawn=receiver|80|0|400\nspawn=long|520|0|400\n")
        for name in ("gg4e08-0000","gg4e08-000a"):
            copytree(picker/"borgs"/name,root/"borgs"/name)
        sender=root/"borgs/gg4e08-0000/gameplay.txt"
        source=sender.read_bytes()
        effects=b"neutral-sparks=" in source
        sound=b"neutral-sound=" in source
        motion=b"neutral-motion-sounds=" in source
        landing=b"neutral-landing-sound=" in source
        swings=[(26,15,15),(27,16,10),(50,10,10),(63,23,103)]
        assert effects==(b"neutral-sparks=" in (root/"borgs/gg4e08-000a/gameplay.txt").read_bytes())
        assert sound==(b"neutral-sound=" in (root/"borgs/gg4e08-000a/gameplay.txt").read_bytes())
        command=[native,"--battle-borg","gg4e08:0000","--borg-variant","normal","--against-borg","gg4e08:000a",
                 "--against-variant","normal","--neutral-response-duel","--battle-stage","example:workshop",
                 "--stage-spawns","attacker","receiver"]
        for args,hp in (([],180),(["sasuke"],150)):
            script=[picker/"play-response.sh",*args]
            log=play(script,root)
            verify(log,hp,effects)
            if sound or motion:
                audible=play(script,root,audio=True)
                assert trace(audible)==trace(log)
                if b"ground-entry-sound=" in source:
                    assert "event=ground-sound " not in audible and "borg-ground-audio: starts=0 " in audible
            if motion:
                assert motion_events(log)==motion_events(audible)==swings
                assert motion_events(log,"1")==motion_events(audible,"1")==([(114,0,16)] if landing else [])
                assert "borg-motion-audio: starts=0" in log and f"borg-motion-audio: starts={4+landing}" in audible
                if b"launch-sound=shot|" in source:
                    assert "borg-launch-audio: starts=0 blocks=0 nonzero=0" in audible
                assert "borg-impact-audio: starts=0 blocks=0 nonzero=0" in audible
                assert "nonzero=1" in next(r for r in audible.splitlines() if "borg-motion-audio:" in r)
            else:
                assert not motion_events(log)
            if sound:
                assert sound_events(log)==sound_events(audible)==[("0",29,1,0,"1"),("0",52,3,1,"1")]
                assert "borg-contact-audio: starts=0 nonzero=0" in log
                assert "borg-contact-audio: starts=2 nonzero=1" in audible
            else:
                assert not sound_events(log)
            if opengl:
                rendered=play(script,root,capture=root/f"{hp}.ppm")
                assert trace(rendered)==trace(log) and motion_events(rendered)==motion_events(log)
                assert motion_events(rendered,"1")==motion_events(log,"1")
            swapped=play(script,root,restart=True,frames=232,audio=sound or motion)
            if motion:
                assert motion_events(swapped)==swings[:2]+([(113,0,16)] if landing else [])
                assert motion_events(swapped,"1")==swings
                assert f"borg-motion-audio: starts={6+landing}" in swapped
            if sound:
                assert sound_events(swapped)==[("0",29,1,0,"1")]
                assert sound_events(swapped,"1")==[("1",29,1,0,"0"),("1",52,3,1,"0")]
                assert "borg-contact-audio: starts=3 nonzero=1" in swapped
            if effects:
                sparks(swapped,"1")
                assert all(r["round"]=="0" for r in rows(swapped,"sparks"))
            # Reverse flight passes above a slope and lands on a higher
            # horizontal surface one tick earlier than the outbound case.
            other=rows(swapped,"reaction","0")
            assert other[-1]["tick"]=="178" and other[-1]["idle"]=="1" and other[-1]["protection"]=="60.00"
            assert abs(float(other[-1]["xyz"].split(",")[1])-35.041)<.001
            control=play([picker/"play-chain.sh",*args],root,frames=157 if motion else 88,audio=motion)
            assert "borg-melee-hit:" not in control and len(rows(control,"close-probe"))==4
            assert not any(k in control for k in IMPACTS)
            assert not sound_events(control)
            if motion:
                # Close range: the bound child may precede the actor's frame
                # 22 crossing. Only two X rows are reached before completion.
                assert motion_events(control)==swings+[(122,22,9),(135,35,103)]
                api=rows(control,"api")
                assert [(r["tick"],r["object"],r["source"]) for r in api if r["event"]=="impact-sound"]==[
                    ("117","2","1")]
                assert "borg-motion-audio: starts=6" in control and "borg-impact-audio: starts=1" in control
        log=play(command,root)
        verify(log,180,effects)
        if effects:
            # Move only the two projected children above the receiver on a
            # disposable copy. Leave the hand, attack rows and latches intact.
            offset=b"0000000042c800004248000041f00000"
            assert source.count(offset)==2
            hand=source.replace(offset,b"0000000044fa00004248000041f00000")
            sender.write_bytes(hand)
            direct=play(command,root,frames=85,audio=sound)
            hand_flashes(direct)
            if motion:
                assert motion_events(direct)==swings
            if sound:
                assert sound_events(direct)==[("0",30,2,0,"1"),("0",53,4,1,"1")]
                assert "borg-contact-audio: starts=2 nonzero=1" in direct
            # The tick-46 ground trail also draws from the cosmetic stream.
            # Compare after both the trail and the second spray have expired.
            for rules, samples in ((source,((28,False),(29,True),(34,True),(72,False))),
                                   (hand,((30,True),(33,True),(42,True),(43,False)))):
                stripped=b"".join(line for line in rules.splitlines(keepends=True)
                                  if not line.startswith((b"neutral-sparks=",b"neutral-wave=",b"neutral-flash-key=")))
                sender.write_bytes(stripped)
                control=play(command,root,frames=85)
                assert not any(k in control for k in IMPACTS)
                sender.write_bytes(rules)
                assert trace(play(command,root,frames=85),effects=False)==trace(control)
                if opengl:
                    for frame, changed in samples:
                        captures=[]
                        for i, data in enumerate((stripped,rules)):
                            sender.write_bytes(data)
                            path=root/f"effect-{frame}-{i}.ppm"
                            result=play(command,root,frames=frame+1,capture=path,frame=frame)
                            captures.append((trace(result,effects=False),path.read_bytes()))
                        before, after=captures
                        assert before[0]==after[0]
                        assert (before[1]!=after[1])==changed, frame
            sender.write_bytes(source)
            print("Delayed waves, hand-only layers, suppression, restart and retirement passed")
        if sound:
            # Use distinct private clips so the ordinary move's binding
            # cannot mask a wrong index or a missing neutral sample.
            pair=b"neutral-sound=0|audio/contact-48.pcm|audio/contact-49.pcm\n"
            assert source.count(pair)==1
            sender.write_bytes(source.replace(pair,b"neutral-sound=0|audio/even.pcm|audio/odd.pcm\n"))
            even,odd=(sender.parent/"audio"/f"{k}.pcm" for k in ("even","odd"))
            even.write_bytes(bytes(4))
            play(command,root,refuse=True)
            odd.write_bytes(b"bad")
            play(command,root,refuse=True)
            odd.write_bytes(b"\0\x10"*2)
            assert "borg-contact-audio: starts=1 nonzero=0" in play(command,root,frames=40,audio=True)
            assert "borg-contact-audio: starts=2 nonzero=1" in play(command,root,frames=70,audio=True)
            sender.write_bytes(source.replace(pair,b""))
            silent=play(command,root,audio=True)
            assert not sound_events(silent) and trace(silent)==trace(log)
            sender.write_bytes(source)
            print("Neutral contact PCM, alternating variants, mute and missing file refusals passed")
        if motion:
            for name in ["motion-10.pcm","explosion.pcm"]+(["landing-impact.pcm"] if landing else []):
                path=sender.parent/"audio"/name
                data=path.read_bytes()
                path.write_bytes(data[:-1])
                play(command,root,refuse=True)
                path.write_bytes(data)
            print("Both swing scripts, interrupted chain, X pose and successful area sound passed")
        if landing:
            sender.write_bytes(source.replace(b"neutral-landing-sound=16|",b"neutral-landing-sound=17|"))
            play(command,root,refuse=True)
            sender.write_bytes(source)
            assert motion_events(log,"1")==[(114,0,16)]
        held=play(command,root,restart=True,frames=232)
        assert "actors=2 restarts=1" in held
        assert any(r["round"]=="0" for r in rows(held,"close","1"))
        assert not any(r["round"]=="0" for r in rows(held,"slash","1"))
        reverse=rows(held,"melee-hit","1")
        assert [r["amount"] for r in reverse]==["32","25","16","8"] and reverse[0]["round"]=="1" and reverse[0]["token"]=="1",reverse
        final=rows(held,"reaction","0")[-1]
        assert final["idle"]=="1" and final["protection"]=="60.00"
        long=play(command[:-1]+["long"],root,frames=130)
        assert len(rows(long,"melee-hit"))==2
        assert rows(long,"reaction","1")[-1]["idle"]=="1"
        assert not motion_events(long,"1")
        # An authored low-HP receiver exercises the complete lethal boundary.
        rules=root/"borgs/gg4e08-000a/gameplay.txt"
        original=rules.read_bytes()
        rules.write_bytes(original.replace(b"health=180\n",b"health=38\n"))
        ko=play(command,root,frames=60)
        hit,=rows(ko,"melee-hit")
        assert hit["amount"]=="39" and hit["hp"]=="0" and hit["ko"]=="1" and "before=300 after=150" in ko
        assert "borg-reaction:" not in ko
        rules.write_bytes(original)
        response=rules.parent/"visual/response.gfnr"
        data=response.read_bytes()
        for broken in (data[:2996],data[:-1],(root/"borgs/gg4e08-0000/visual/response.gfnr").read_bytes()):
            response.write_bytes(broken)
            play(command,root,refuse=True)
        response.unlink()
        play(command,root,refuse=True)
        print("Interrupted chain, reverse side, ground return, KO Force and invalid banks passed")


if __name__=="__main__":
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    parser.add_argument("picker",type=Path)
    parser.add_argument("--opengl",action="store_true")
    args=parser.parse_args()
    exercise(args.native.resolve(strict=True),args.picker.resolve(strict=True),args.opengl)
