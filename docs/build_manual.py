#!/usr/bin/env python3
"""Builds BigPuff-User-Manual.pdf from the text below. Component tables are read from ../dsp/Versions.h.
Needs Google Chrome or Chromium. Refresh the screenshots with test/docshots.cpp."""
import re,subprocess,shutil,pathlib,os
H=pathlib.Path(__file__).resolve().parent
src=(H/'../dsp/Versions.h').read_text()
names="R2 C1 R14 R9 C10 R13 R22 C4 R23 C5 R19 R20 R17 C12 C6 R18 R21 C13 R12 R16 R15 C11 C7 R11 R10 C9 R5 R8 C8 C3 R7 R3 R6 R4 C2 hfe".split()
def fmt(t):
    t=t.strip().split(); v=float(t[0]); u=t[1] if len(t)>1 else ''
    if u=='U' and v<.02: v,u=v*1000,'N'
    return f"{v:g}"+{'K':'k','U':'µ','N':'n','P':'p','':''}[u]
ped=[]
for m in re.finditer(r'\{"([^"]+)","(\d+)","([^"]*)",(.*?)"([^"]*)","([^"]*)"(,1)?\}',src,re.S):
    if m[7]: continue
    vals=[x for x in m[4].replace('SI914','').replace('\n','').split(',') if x.strip()]
    ped.append((m[1].title().replace("'S","'s").replace('Nyc','NYC'),m[2],m[3],dict(zip(names,map(fmt,vals[:36]))),m[5],m[6]))
assert len(ped)==9
short={'Proto Triangle':'Proto','Green Russian':'Green','Black Russian':'Black','NYC Reissue':'NYC',"Ram's Head":"Ram's",'Violet Ram':'Violet','Red + Black':'Red+Blk'}
groups=[('Q4 input booster',names[0:9]),('Q3 first clipper',names[9:17]),('Q2 second clipper',names[17:25]),('Tone stack',names[25:29]),('Q1 recovery',names[29:35])]
rows=''
for g,ks in groups:
    rows+=f'<tr class=g><td colspan=10>{g}</td></tr>'
    for k in ks:
        ny=ped[-1][3][k]; rows+=f'<tr><th>{k}</th>'+''.join(f'<td{" class=d" if p[3][k]!=ny else ""}>{p[3][k]}</td>' for p in ped)+'</tr>'
rows+='<tr class=g><td colspan=10>Semiconductors</td></tr><tr><th>Transistor</th>'+''.join(f'<td>{p[4].replace("UNMARKED","unmarked")}</td>' for p in ped)+'</tr><tr><th>Gain used</th>'+''.join(f'<td>{p[3]["hfe"]}</td>' for p in ped)+'</tr><tr><th>D1 to D4</th>'+''.join(f'<td>{p[5]}</td>' for p in ped)+'</tr>'
comp='<table class=comp><thead><tr><th></th>'+''.join(f'<th>{short.get(p[0],p[0])}<br><small>{p[1]}</small></th>' for p in ped)+f'</tr></thead><tbody>{rows}</tbody></table>'
op=re.search(r'const struct \{ double ([^;]+);.*?=\s*\{(.*?)\};',src,re.S); opn=[x.strip() for x in op[1].split(',')]; opv=[fmt(x) for x in op[2].replace('\n','').split(',')]; assert len(opn)==len(opv)
ov=dict(zip(opn,opv)); og=[('IC1A boost','C1 R1 R2'),('IC1B filter','R3 R4 C2 C3 R5 R6 C4'),('IC2 clipper','R8 C6 R9 C7 R10'),('Tone stack','C9 R12 C8 R11 C10'),('Bypass / out','C11 R13 R14 R15')]
opt='<table class=op><tbody>'+''.join(f'<tr><th>{g}</th><td>'+' &nbsp; '.join(f'<b>{k}</b> {ov[k]}' for k in ks.split())+'</td></tr>' for g,ks in og)+'</tbody></table>'
# measured on the plugin's own circuit engine (440 Hz small signal to the second clipper; tone stack at 5)
meas=[('Proto Triangle','1970','62','1130','The earliest hand-wired version. Its large 0.68 to 1 µF coupling caps let the lows through.'),
('Triangle','1971','64','950','High gain with small 0.1 µF coupling caps, so it is tighter in the lows than the Proto.'),
("Ram's Head",'1973','64','900','High gain and big 0.47 µF caps into the first clipper, then tiny ones into the second.'),
('Violet Ram','1973','62','760','The lowest scoop of the transistor pedals, with the most treble filtering (560 pF caps).'),
('Op-Amp','1978','70','600','A different circuit: three op-amp stages, a resonant low-pass near 1 kHz and six clipping diodes. The most gain here.'),
('Red + Black','1979','68','1010','Hot MPSA18 transistors and the deepest scoop. This circuit had the tone bypass switch.'),
('Civil War','1991','52','1430','First Sovtek. Larger emitter resistors mean less gain and more note definition. Brightest of the three Russians.'),
('Green Russian','1994','52','1430','As Civil War, with slightly larger filter caps, so slightly smoother.'),
('Black Russian','1998','52','1430','Between the other two Russians. All three sound close.'),
('NYC Reissue','2000','55','1350','The default. 390 ohm emitter resistors in the clippers and Schottky diodes, which clip early and hard.')]
mt='<table class=ped><thead><tr><th>Pedal</th><th>Year</th><th>Max gain</th><th>Mid scoop</th><th>Character</th></tr></thead><tbody>'+''.join(f'<tr><td><b>{a}</b></td><td>{b}</td><td>{c} dB</td><td>{d} Hz</td><td>{e}</td></tr>' for a,b,c,d,e in meas)+'</tbody></table>'
def call(img,pts,cap): return f'<figure><div class=shot><img src="img/{img}">'+''.join(f'<i style="left:{x/9.6:.2f}%;top:{y/7.2:.2f}%">{n}</i>' for n,x,y in pts)+f'</div><figcaption>{cap}</figcaption></figure>'
html=f'''<!doctype html><html lang=en><meta charset=utf-8><title>Big Puff - Fuzzstortion User Manual</title><style>
@page{{size:Letter;margin:18mm 18mm 18mm;@bottom-center{{content:counter(page);font:9pt "Liberation Sans",Arial,sans-serif;color:#777}}}}
@page cover{{margin:0;@bottom-center{{content:""}}}}
*{{box-sizing:border-box}} body{{margin:0;font:11pt/1.5 "Liberation Sans",Arial,sans-serif;color:#1c1830;-webkit-print-color-adjust:exact;print-color-adjust:exact}}
.cover{{page:cover;height:279mm;background:#0a0712;color:#f4f0ff;padding:24mm 20mm;display:flex;flex-direction:column;break-after:page}}
.cover img{{width:100%;border:3px solid #ff1acc}} .cover h1{{font:bold 34pt "DejaVu Serif",serif;color:#fff;margin:0 0 2mm}} .cover .s{{font:bold 13pt "DejaVu Sans Mono",monospace;color:#ffe020;letter-spacing:.42em;margin-bottom:12mm}}
.cover .m{{font:12pt "DejaVu Sans Mono",monospace;color:#20b2a4;margin-top:10mm}} .cover .f{{margin-top:auto;color:#a9a0c0;font-size:10pt}}
h2{{font:bold 19pt "DejaVu Serif",serif;color:#c0103a;margin:0 0 4mm;padding-bottom:2mm;border-bottom:3px solid #20b2a4;break-after:avoid}} section{{break-before:page}} section.c{{break-before:auto;margin-top:9mm}}
h3{{font:bold 12pt "Liberation Sans",Arial,sans-serif;color:#2a1a6a;margin:5mm 0 1.5mm;break-after:avoid}} p{{margin:0 0 3mm}} ul,ol{{margin:0 0 3mm;padding-left:6mm}} li{{margin-bottom:1.3mm}}
table{{border-collapse:collapse;width:100%;margin:0 0 4mm;font-size:10pt}} td,th{{text-align:left;vertical-align:top;padding:1.5mm 2mm;border-bottom:1px solid #d9d4e6}} thead th{{background:#1a1040;color:#fff;border:0}} tr{{break-inside:avoid}}
.k td:first-child{{white-space:nowrap;font-weight:bold}} .ped td:nth-child(-n+4){{white-space:nowrap}}
.comp{{font-size:8pt;margin-bottom:0}} .comp td,.comp th{{padding:.42mm 1.2mm;line-height:1.15}} .comp td.d{{color:#c0103a;font-weight:bold}} .comp .g td{{background:#e8f5f3;font-weight:bold;color:#0d6b62}} .comp small{{font-weight:normal}} .op th{{width:32mm}}
figure{{margin:3mm 0 4mm;break-inside:avoid}} .shot{{position:relative;width:112mm;margin:0 auto}} .shot img{{display:block;width:100%;border:1px solid #333}} .w9 .shot{{width:96mm}} figcaption{{text-align:center;color:#635c7a;font-size:9.5pt;margin-top:1.5mm}}
.shot i{{position:absolute;transform:translate(-50%,-50%);width:6mm;height:6mm;border-radius:50%;background:#fff;border:1.6px solid #c0103a;color:#c0103a;font:bold 9pt/5.2mm "Liberation Sans",Arial,sans-serif;text-align:center}}
.note{{background:#fff6dc;border:1px solid #e8c860;padding:3mm 4mm;margin:0 0 4mm;break-inside:avoid}} .warn{{background:#ffe9ec;border-color:#e57a8c}} .toc{{columns:2;list-style:none;padding:0}} .toc a{{color:#1c1830;text-decoration:none}} code{{font:9.5pt "DejaVu Sans Mono",monospace;background:#f1eef8;padding:0 1mm;overflow-wrap:anywhere}} a{{color:#2a1a9a}}
</style>
<div class=cover><h1>Big Puff</h1><div class=s>FUZZSTORTION</div><img src="img/main.png"><div class=m>USER MANUAL &middot; VERSION 1.0</div><div class=m style="margin-top:3mm">VST3 plugin and standalone app</div><div class=f>LexLongcoding &middot; github.com/LexLongcoding/BigPuff</div></div>

<section style="break-before:auto"><h2 id=s1>1. Welcome</h2>
<p>Big Puff is a fuzz pedal with ten circuits inside. It simulates ten versions of a classic American and Russian fuzz, from a hand-wired 1970 unit to the 2000 New York reissue, resistor by resistor, and puts them behind the front of an old bar-top fruit machine. The knobs are slot reels. Pick a pedal, set three reels, play.</p>
<ul><li>Ten switchable pedals, including the 1978 op-amp version</li><li>Sustain, Tone and Volume, plus a tone bypass switch on every pedal</li><li>Zero latency reported to your DAW, with 4x oversampling</li><li>11 factory presets and unlimited presets of your own</li><li>A standalone app for playing live without a DAW</li></ul>
<h3>Contents</h3><ul class=toc>{''.join(f'<li><a href="#s{i}">{i}. {t}</a></li>' for i,t in enumerate(['Welcome','Installing','Quick start','The front panel','The ten pedals','Tone and tone bypass','Presets','The standalone app','Using it in a DAW','Settings to try','Troubleshooting','Specifications and credits','Component values'],1))}</ul></section>

<section class=c><h2 id=s2>2. Installing</h2>
<p>Download the zip for your system from <a href="https://github.com/LexLongcoding/BigPuff/releases/latest">github.com/LexLongcoding/BigPuff/releases</a> and unzip it. Copy the whole <code>BigPuff.vst3</code> item, which is a folder on Windows and Linux, then rescan plugins in your DAW.</p>
<table class=k><thead><tr><th>System</th><th>Copy BigPuff.vst3 to</th></tr></thead><tr><td>Windows (64-bit)</td><td><code>C:\\Program Files\\Common Files\\VST3</code></td></tr><tr><td>macOS</td><td><code>/Library/Audio/Plug-Ins/VST3</code></td></tr><tr><td>Linux (64-bit)</td><td><code>~/.vst3</code></td></tr></table>
<p>The standalone app runs from any folder. On Windows it is <code>BigPuffStandalone.exe</code>.</p>
<div class=note><b>Security warnings.</b> The files are not code-signed. On Windows, if SmartScreen appears, choose <b>More info</b>, then <b>Run anyway</b>. On macOS, if the plugin is blocked, run <code>xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/BigPuff.vst3</code> in Terminal.</div></section>

<section class=c><h2 id=s3>3. Quick start</h2>
<h3>In a DAW</h3><ol><li>Put Big Puff on an audio track and choose your guitar input for that track.</li><li>Turn on the track's input monitoring. You should now hear fuzz as you play.</li><li>Add an amp or amp-and-cab simulator <b>after</b> Big Puff.</li></ol>
<h3>Standalone</h3><ol><li>Open the app and click <b>AUDIO</b>. Choose your interface as input and output, and the channel your guitar is on.</li><li>Click <b>LIVE</b>. It always starts off, so nothing makes a sound until you ask.</li></ol>
<h3>Then, in both</h3><ol><li>Play hard and watch the INPUT meter. Drag the INPUT value until your loudest hits reach yellow.</li><li>Click a pedal in the table. Drag the reels up or down. Or press <b>SPIN</b> and see what you win.</li></ol>
<div class=note><b>Why does it sound fizzy on its own?</b> Because the real pedal does too. A fuzz is made to be heard through a guitar speaker, which removes most of the harsh top end. Any cab simulator does the same job.</div></section>

<section><h2 id=s4>4. The front panel</h2>
{call('main.png',[(1,20,60),(2,20,215),(3,20,375),(4,20,535),(5,480,150),(6,150,445),(7,370,445),(8,592,445),(9,250,640),(10,710,640),(11,480,637),(12,940,60),(13,940,215),(14,940,375),(15,940,535)],'The plugin window. Drag its edges to resize it.')}
<table class=k><thead><tr><th>Control</th><th>What it does</th></tr></thead>
<tr><td>1 POWER</td><td>Turns the effect on, or passes your dry signal through.</td></tr><tr><td>2 TONE</td><td>IN uses the tone stack. BYPASS takes it out of the circuit. See chapter 6.</td></tr><tr><td>3 SPIN</td><td>Random sustain, tone and pedal. Volume always returns to where it was.</td></tr><tr><td>4 PARTS</td><td>Shows every component of the selected pedal, including its diodes.</td></tr>
<tr><td>5 Pay table</td><td>Click a pedal to play it. The change fades over 30 ms, so it does not click.</td></tr><tr><td>6 SUSTAIN</td><td>How hard the clipping stages are driven.</td></tr><tr><td>7 TONE</td><td>0 is dark and bassy, 10 is bright and thin, 5 is the classic mid scoop.</td></tr><tr><td>8 VOLUME</td><td>Output level of the pedal.</td></tr>
<tr><td>9 INPUT</td><td>Trims the level going in, by up to 24 dB either way, with a meter.</td></tr><tr><td>10 OUTPUT</td><td>Trims the level going out, by up to 24 dB either way, with a meter.</td></tr><tr><td>11 PRESET</td><td>The current preset. It reads EDITED once you change something. Click it to open the list.</td></tr><tr><td>12 to 15</td><td>SAVE and LOAD presets, and step to the NEXT or PREV one.</td></tr></table>
<p><b>Working the reels:</b> drag up or down, or use the mouse wheel. Hold Shift for fine steps. Double-click to reset a reel to 5 or a trim to 0 dB.</p></section>

<section><h2 id=s5>5. The ten pedals</h2>
<p>Every pedal keeps the same three controls. What changes is the circuit behind them: how much gain it has, which frequencies reach the clippers, and where the tone stack scoops the mids.</p>{mt}
<p>Max gain is measured in the plugin's own circuit at 440 Hz with SUSTAIN at 10, up to the second clipping stage. Mid scoop is the deepest point of the tone stack with TONE at 5.</p>
<div class=note><b>Fair comparisons.</b> The originals are not equally loud. Big Puff evens them out at the default volume, so you hear the change in tone rather than in level.</div></section>

<section><h2 id=s6>6. Tone and tone bypass</h2>
<p>The TONE reel blends a low-pass and a high-pass filter. In the middle neither one passes much midrange, which gives the famous scoop: huge on its own, but easy to lose behind a loud band.</p>
<p><b>TONE BYPASS</b> removes the filters, so the mids come back and the sound gets thicker and more direct. The tone reel then has no effect and shows BYPASSED. The bypass uses the network from the original 1979 circuit, and the 1978 op-amp pedal uses its own. The volume stays within about 2 dB when you switch.</p>
<div class=w9>{call('byp.png',[],'Tone bypassed: the middle reel is out of the circuit.')}</div></section>

<section class=c><h2 id=s7>7. Presets</h2>
<p>A preset stores sustain, tone, volume, tone bypass and the pedal. It does not store the INPUT and OUTPUT trims, because those belong to your guitar and interface. Your DAW project saves everything, trims included.</p>
<h3>Saving</h3><p>Click <b>SAVE</b>, enter up to 12 characters by clicking the letters or typing, and click <b>SAVE</b> again. RUB deletes a letter. Saving under an existing name of yours replaces it. Factory names are protected.</p><div class=w9>{call('save.png',[],'Enter your name, arcade style.')}</div>
<h3>Loading and deleting</h3><p>Click <b>LOAD</b> and choose a line. To delete one of your own, click <b>DELETE</b>, then <b>SURE?</b>.</p>
<h3>Where they live</h3><p>Presets are small text files, shared by the plugin and the standalone app. Copy the folder to back them up or move them to another computer.</p>
<table class=k><tr><td>Windows</td><td><code>%APPDATA%\\Big Puff\\Presets</code></td></tr><tr><td>macOS</td><td><code>~/Library/Application Support/Big Puff/Presets</code></td></tr><tr><td>Linux</td><td><code>~/.config/Big Puff/Presets</code></td></tr></table></section>

<section><h2 id=s8>8. The standalone app</h2>
<p>The app adds two buttons. <b>LIVE</b> opens and closes the sound, and <b>AUDIO</b> chooses your devices.</p>
<div class=w9>{call('audio.png',[],'Audio setup. Use the arrows to step through the choices.')}</div>
<table class=k><thead><tr><th>Setting</th><th>Advice</th></tr></thead><tr><td>Input device</td><td>Your audio interface. Use its instrument (Hi-Z) input for guitar or bass.</td></tr><tr><td>Input channel</td><td>The jack your guitar is plugged into. The sound comes out of both speakers.</td></tr><tr><td>Output device</td><td>Best on the same interface as the input.</td></tr><tr><td>Buffer size</td><td>Smaller means less delay. If you hear crackles, go one step larger.</td></tr><tr><td>Windows mode</td><td>SHARED works everywhere. EXCLUSIVE has the least delay, but other apps go silent while it is on. Windows only.</td></tr></table>
<p>Changing a device, buffer or mode switches LIVE off, so a new setup never starts at full blast.</p>
<div class="note warn"><b>Protect your ears and speakers.</b> A fuzz has a lot of gain. With a built-in microphone and speakers it will howl at once. Use headphones, and start with VOLUME low.</div></section>

<section><h2 id=s9>9. Using it in a DAW</h2><ul>
<li><b>Monitoring delay</b> comes from your DAW's buffer. Big Puff adds none to compensate for. A buffer of 128 samples or less feels immediate to most players.</li><li><b>Automation:</b> Sustain, Tone, Volume, Tone Bypass, Version, both trims and Bypass can all be automated.</li><li><b>Mono and stereo:</b> if both channels are identical, one circuit runs and feeds both sides. A true stereo signal gets a circuit per side and uses about twice the CPU.</li><li><b>Order:</b> tuner, compressor and wah go before the fuzz. Amp, cab, delay and reverb go after.</li></ul></section>

<section class=c><h2 id=s10>10. Settings to try</h2>
<table class=ped><thead><tr><th>Sound</th><th>Pedal</th><th>Sus</th><th>Tone</th><th>Notes</th></tr></thead>
<tr><td><b>Wall of guitars</b></td><td>Op-Amp</td><td>8</td><td>6</td><td>Double-track it and pan the takes left and right.</td></tr><tr><td><b>Singing lead</b></td><td>Violet Ram</td><td>8</td><td>5.5</td><td>Neck pickup, delay after the amp.</td></tr><tr><td><b>Doom riff</b></td><td>Ram's Head</td><td>9</td><td>4</td><td>Tune down. Lower TONE until the low string blooms.</td></tr><tr><td><b>Fuzz bass</b></td><td>Green Russian</td><td>6</td><td>2.5</td><td>Blend with a clean copy of the track to keep the bottom solid.</td></tr><tr><td><b>Cut through a band</b></td><td>Red + Black</td><td>8</td><td>Bypass</td><td>The mids come back, so it stands forward in the mix.</td></tr><tr><td><b>Light grit</b></td><td>Green Russian</td><td>1.5</td><td>5</td><td>Raise VOLUME to about 8. Clean up with your guitar's volume knob.</td></tr><tr><td><b>Classic New York</b></td><td>NYC Reissue</td><td>5</td><td>5</td><td>Everything at noon. A good place to start.</td></tr></table></section>

<section><h2 id=s11>11. Troubleshooting</h2>
<table class=k><thead><tr><th>Problem</th><th>Try this</th></tr></thead>
<tr><td>Not in my DAW's list</td><td>Check that you copied the whole <code>BigPuff.vst3</code> folder, that your DAW is 64-bit and supports VST3, then rescan.</td></tr><tr><td>No sound in the DAW</td><td>Turn on input monitoring for the track. Check that the INPUT meter moves.</td></tr><tr><td>No sound in the app</td><td>LIVE must read ON. Open AUDIO and check the status line, device and channel.</td></tr><tr><td>Cannot open device</td><td>Close other apps that use the interface, or switch WINDOWS MODE to SHARED.</td></tr><tr><td>Crackles</td><td>Use a larger buffer.</td></tr><tr><td>Weak, clean sound</td><td>Raise INPUT until your hardest hits reach yellow, then raise SUSTAIN.</td></tr><tr><td>Too much noise</td><td>High sustain also amplifies pickup hum. Lower SUSTAIN or put a noise gate before Big Puff.</td></tr><tr><td>Tone reel does nothing</td><td>The tone stack is bypassed. Click TONE.</td></tr></table>
<p>Still stuck? Open an issue at <a href="https://github.com/LexLongcoding/BigPuff/issues">github.com/LexLongcoding/BigPuff/issues</a> with your system, DAW and what happened.</p></section>

<section class=c><h2 id=s12>12. Specifications and credits</h2>
<table class=k><tr><td>Formats</td><td>VST3 and standalone, 64-bit</td></tr><tr><td>Channels</td><td>Stereo in, stereo out</td></tr><tr><td>Latency</td><td>0 samples reported</td></tr><tr><td>Oversampling</td><td>4x up to 48 kHz, 2x at 88.2 and 96 kHz, none at 176.4 kHz and above</td></tr><tr><td>Method</td><td>Each gain stage is solved as a complete circuit for every sample, including its load on the stage before it</td></tr><tr><td>Accuracy</td><td>Transistor pedals: within about 5% of full-circuit SPICE simulations in our tests, usually closer</td></tr></table>
<h3>Where the circuits come from</h3><p>Nine pedals use component values from Kit Rae's traces of original units at <a href="https://www.bigmuffpage.com">bigmuffpage.com</a>. The 1978 op-amp pedal uses the stock values in Aion FX's published schematic of that circuit, checked against mirosol's layout at tagboardeffects.blogspot.com.</p>
<h3>Judgment calls</h3><ul><li>Schematics do not list transistor gain, so typical figures for each type are used. They are in chapter 13.</li><li>The op-amp pedal's volume control is linear here. The original is logarithmic.</li><li>Two units of the same pedal often sounded different. These are ten specific examples, not the only versions.</li></ul>
<h3>Software used</h3><p>DPF and pugl (ISC license), miniaudio (public domain or MIT-0) and font8x8 (public domain).</p>
<p>Big Puff is an independent project. It is not affiliated with or endorsed by Electro-Harmonix, Sovtek or the makers of Cherry Master. Product names are used only to identify the circuits that were studied.</p></section>

<section><h2 id=s13>13. Component values</h2><p style="margin-bottom:1mm">Resistors in ohms, capacitors in farads. All pots are 100k linear. <b style="color:#c0103a">Red</b> marks a difference from the NYC Reissue.</p>{comp}</section>
<section><h3 style="margin-top:0">1978 op-amp pedal</h3><p>Part numbers follow the Aion FX schematic. Sustain and Tone are 10k linear, Volume is 100k. IC1 is a 4558, IC2 a 741, with six 1N914 diodes.</p>{opt}
<h3>The tone bypass parts</h3><p>In bypass, every transistor pedal uses the 1979 network: 0.1µ, 150k and 0.1µ in series from the second clipper to C3.</p></section></html>'''
(H/'manual.html').write_text(html)
ch=next(c for c in('google-chrome','chromium','chromium-browser','google-chrome-stable') if shutil.which(c))
subprocess.run([ch,'--headless','--no-sandbox','--disable-gpu','--no-pdf-header-footer',f'--print-to-pdf={H/"BigPuff-User-Manual.pdf"}',f'file://{H/"manual.html"}'],check=True,capture_output=True)
