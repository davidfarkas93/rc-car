#!/usr/bin/env python3
"""Reproducible HS-005 assembly plan. All coordinates are mm, top view."""
from pathlib import Path
import uuid, json, csv, math, html

ROOT=Path(__file__).resolve().parent
def uid(): return str(uuid.uuid4())
def q(s): return json.dumps(str(s))
def n(v): return f'{v:.4f}'.rstrip('0').rstrip('.') if v else '0'
def xy(p): return f'{n(p[0])} {n(p[1])}'
X=lambda c: round(4.67+(c-1)*2.54,4)
Y=dict(zip('JIHGFEDCBA',[12.7,15.24,17.78,20.32,22.86,30.48,33.02,35.56,38.1,40.64]))
Y.update(TN=2.54,TP=5.08,BN=48.26,BP=50.8)
def hole(h):
    row=''.join(c for c in h if c.isalpha()); col=int(''.join(c for c in h if c.isdigit()))
    return (X(col),Y[row])
upper=['+5V','GND','GPIO13','GPIO12','D3_GPIO14','D2_GPIO27','D1_GPIO26','D0_GPIO25','GPIO33','GPIO32','GPIO35','GPIO34','GPIO39_VN','GPIO36_VP','EN']
lower=['+3V3','GND','GPIO15','GPIO2','GPIO4','GPIO16_RX2','GPIO17_TX2','GPIO5','GPIO18','GPIO19','GPIO21','GPIO3_RX0','GPIO1_TX0','GPIO22','GPIO23']
upper_labels=['VIN','GND','D13','D12','D14','D27','D26','D25','D33','D32','D35','D34','VN','VP','EN']
lower_labels=['3V3','GND','D15','D2','D4','RX2','TX2','D5','D18','D19','D21','RX0','TX0','D22','D23']
pinout_reference=json.loads((ROOT/'esp32-pinout-reference.json').read_text())
assert upper_labels==pinout_reference['upper'] and lower_labels==pinout_reference['lower']
strip={}
for c in range(1,31):
    strip['U',c]=upper[c-15] if 15<=c<=29 else f'UNUSED_U{c}'
    strip['L',c]=lower[c-15] if 15<=c<=29 else f'UNUSED_L{c}'
for c,net in {4:'+5V',6:'GND',10:'+5V',12:'GND'}.items(): strip['U',c]=net
for c,net in {5:'D0_GPIO25',6:'D1_GPIO26',7:'D2_GPIO27',8:'D3_GPIO14',9:'GND',11:'GND',12:'+3V3'}.items(): strip['L',c]=net
holes={}
for row,y in Y.items():
    for c in range(1,31):
        h=f'{row}{c}'; x=X(c)
        net=('GND' if row in ('TN','BN') else '+5V' if row in ('TP','BP') else strip['U' if row in 'FGHIJ' else 'L',c])
        holes[h]=(x,y,net)
nets={s:i+1 for i,s in enumerate(sorted(set(v[2] for v in holes.values())))}
components=[]
def add(ref,value,hs,kind='connector',diam=0):
    components.append(dict(ref=ref,value=value,holes=hs,kind=kind,diam=diam,uuid=uid()))
add('U1','ESP-WROOM-32-ESP32S / HESTORE 10044679', [f'J{c}' for c in range(15,30)]+[f'B{c}' for c in range(15,30)],'esp')
add('J1','5V IN TO VIN: 1=GND 2=+5V',['TN2','TP2'])
add('J2','MOTH: D0 D1 D2 D3 GND',[f'A{c}' for c in range(5,10)])
add('C1','1000uF / 16V',['J4','J6'],'polar',10)
add('C2','470uF / 16V',['J10','J12'],'polar',8)
add('C3','10uF / 25V',['C12','C11'],'polar',5)
add('C4','100nF / VIN decoupling',['H15','H16'],'cap',2)
for i,c in enumerate(range(5,9),1): add(f'R{i}','10k',[f'C{c}',f'BN{c}'],'resistor')
jumps=[]
def jump(a,b,ref=None):
    assert holes[a][2]==holes[b][2],(a,b)
    ref=ref or f'W{len(jumps)+1:02d}'
    jumps.append(dict(ref=ref,a=a,b=b,net=holes[a][2]))
    add(ref,'Insulated jumper',[a,b],'wire')
for a,b in [('TP4','I4'),('TN6','I6'),('TP10','I10'),('TN12','I12'),
            ('TP15','I15'),('TN16','I16'),('TP30','BP30'),('TN1','BN1'),
            ('H22','D5'),('H21','D6'),('H20','D7'),('H19','D8'),
            ('BN9','D9'),('A16','B11'),('A15','B12')]: jump(a,b)
jump('A16','BN16',ref='W18')

# Intermediate points are insulated bends,
# never solder joints; only the two listed holes are soldered.
def wirepath(w):
    a,b=hole(w['a']),hole(w['b'])
    if w['ref'] in ('W09','W10','W11','W12'):
        lane=30.9+int(w['ref'][1:])%4*.5
        return [a,(a[0],lane),(b[0],lane),b]
    return [a,b]

# Native PCB. B.Cu is existing strip copper; Dwgs.User is insulated wire.
pcb=['(kicad_pcb (version 20241229) (generator "hs005-assembly")',
     '(general (thickness 1.6)) (paper "A4")',
     '(layers (0 "F.Cu" signal) (31 "B.Cu" signal) (36 "B.SilkS" user "b.silkscreen") (37 "F.SilkS" user "f.silkscreen") (38 "B.Mask" user) (39 "F.Mask" user) (40 "Dwgs.User" user "user.drawings") (44 "Edge.Cuts" user) (49 "F.Fab" user))',
     '(setup (pad_to_mask_clearance 0))','(net 0 "")']
for name,num in nets.items(): pcb.append(f'(net {num} {q(name)})')
def line(a,b,layer='F.SilkS',w=.15):
    return f'(gr_line (start {xy(a)}) (end {xy(b)}) (stroke (width {w}) (type default)) (layer {q(layer)}) (uuid {uid()}))'
def text(s,p,size=.85,layer='F.SilkS',angle=0):
    return f'(gr_text {q(s)} (at {xy(p)} {angle}) (layer {q(layer)}) (uuid {uid()}) (effects (font (size {size} {size}) (thickness .12))))'
def pad(num,p,net,overlay=False):
    physical='smd circle' if overlay else 'thru_hole circle'
    drill='' if overlay else '(drill 1)'
    layers='"F.Cu" "F.Mask"' if overlay else '"*.Cu" "*.Mask"'
    return f'(pad {q(num)} {physical} (at {xy(p)}) (size 1.7 1.7) {drill} (layers {layers}) (net {nets[net]} {q(net)}))'
pcb.append('(footprint "HS005:StockHoles" (layer "F.Cu") (at 0 0) (uuid '+uid()+') (attr board_only exclude_from_pos_files exclude_from_bom)')
pcb.extend(pad(h,(x,y),net) for h,(x,y,net) in holes.items());pcb.append(')')
stock_edges=[]
for c in range(1,31):
    for rows in ['FGHIJ','ABCDE']:
        present=sorted([f'{r}{c}' for r in rows if f'{r}{c}' in holes],key=lambda h:holes[h][1])
        stock_edges.extend(zip(present,present[1:]))
for r in ['TN','TP','BN','BP']: stock_edges.extend((f'{r}{c}',f'{r}{c+1}') for c in range(1,30))
for a,b in stock_edges:
    net=holes[a][2]
    pcb.append(f'(segment (start {xy(hole(a))}) (end {xy(hole(b))}) (width 1.4) (layer "B.Cu") (net {nets[net]}) (uuid {uid()}))')
outline=[(0,0),(83,0),(83,10),(79.8,10),(79.8,41.5),(83,41.5),(83,54),(0,54),(0,0)]
pcb.extend(line(a,b,'Edge.Cuts',.05) for a,b in zip(outline,outline[1:]))
for c in range(1,31): pcb.append(text(str(c),(X(c),9),.65))
for r in 'ABCDEFGHIJ':
    if r not in 'FG': pcb.append(text(r,(1.7,Y[r]),.7))
pcb.append(text('RC CAR / HS-005',(44,46),1))
pcb.append(text('J1: 5V IN -> ESP32 VIN',(21,1),1))
pcb.append(text('W05: +5V -> VIN',(47,18),1,'Dwgs.User'))
pcb.append(text('D0 D1 D2 D3 GND',(22,44),.8))
pcb.append(text('USB: PROGRAMMING ONLY',(17,25),1,'Dwgs.User'))
pcb.append(text('REMOVE ESP32 TO PROGRAM',(17,27),.85,'Dwgs.User'))
pcb.append(text('ANTENNA\nNO COPPER / WIRES',(88,26),1,'Dwgs.User',90))
for comp in components:
    ref,value,hs=comp['ref'],comp['value'],comp['holes']; pts=[hole(h) for h in hs]
    origin=pts[0]
    pcb.append(f'(footprint "HS005:{comp["kind"]}_{ref}" (layer "F.Cu") (at {xy(origin)}) (uuid {comp["uuid"]}) (attr through_hole)')
    for field,val,yoff in [('Reference',ref,-1.8),('Value',value,1.8)]:
        pcb.append(f'(property {q(field)} {q(val)} (at 0 {yoff}) (layer "F.Fab") (effects (font (size .7 .7) (thickness .1))))')
    for i,h in enumerate(hs,1): pcb.append(pad(i,(hole(h)[0]-origin[0],hole(h)[1]-origin[1]),holes[h][2],overlay=True))
    if comp['kind']=='wire':
        path=wirepath(next(w for w in jumps if w['ref']==ref))
        for a,b in zip(path,path[1:]):
            aa=(a[0]-origin[0],a[1]-origin[1]);bb=(b[0]-origin[0],b[1]-origin[1])
            pcb.append(f'(fp_line (start {xy(aa)}) (end {xy(bb)}) (stroke (width .45) (type default)) (layer "Dwgs.User"))')
    pcb.append(')')
    if comp['kind']=='esp':
        for yy in (12.7,38.1):
            a=(X(15)-1.27,yy-1.27);b=(X(29)+1.27,yy+1.27)
            pcb.append(f'(gr_rect (start {xy(a)}) (end {xy(b)}) (stroke (width .2) (type default)) (fill none) (layer "F.SilkS") (uuid {uid()}))')
        pcb.append(f'(gr_rect (start 34.5 11.25) (end 86.5 39.55) (stroke (width .2) (type dash)) (fill none) (layer "F.Fab") (uuid {uid()}))')
        pcb.append(text('ESP32 / HESTORE 10044679 / USB <',(60,26),1,'F.Fab'))
        for i,h in enumerate(hs): pcb.append(text((upper_labels+lower_labels)[i],(hole(h)[0],10.1 if i<15 else 42.5),.65,'F.Fab',90))
    elif comp['kind'] in ('polar','cap'):
        center=((pts[0][0]+pts[1][0])/2,(pts[0][1]+pts[1][1])/2);rad=comp['diam']/2
        pcb.append(f'(gr_circle (center {xy(center)}) (end {xy((center[0]+rad,center[1]))}) (stroke (width .15) (type default)) (fill none) (layer "F.SilkS") (uuid {uid()}))')
        pcb.append(text(ref,(center[0],center[1]-rad-1),.7))
        if comp['kind']=='polar': pcb.append(text('+',(pts[0][0],pts[0][1]-1.5),.7))
    elif comp['kind']=='resistor':
        pcb.append(line(pts[0],pts[1],'F.Fab',.2))
        pcb.append(line((pts[0][0],43),(pts[1][0],46.6),'F.Fab',1.4))
pcb.append(f'(zone (net 0) (net_name "") (layers "F.Cu" "B.Cu") (uuid {uid()}) (hatch edge .5) (keepout (tracks not_allowed) (vias not_allowed) (pads not_allowed) (copperpour not_allowed) (footprints not_allowed)) (polygon (pts (xy 79.5 10) (xy 100 10) (xy 100 41.5) (xy 79.5 41.5))))')
pcb.append(')')
# These are assembly annotations on an already manufactured breadboard.
pcb=[p.replace('"F.SilkS"','"F.Fab"') if not p.startswith('(layers') else p for p in pcb]
(ROOT/'rc-car.kicad_pcb').write_text('\n'.join(pcb))

# Self-contained schematic symbols. No installed symbol library is required.
external=[]
def ext(ref,value,pins):
    external.append(dict(ref=ref,value=value,pins=pins,holes=[],kind='external',uuid=uid()))
ext('BT1','7.2V NiMH BATTERY',[('+','BAT_PLUS'),('-','BAT_NEG')])
ext('F1','FUSE / rating per motor stall current',[('IN','BAT_PLUS'),('OUT','FUSED_PLUS')])
ext('SW1','PSM20V11A / LATCHING POWER MODULE',[('IN+','FUSED_PLUS'),('IN-','BAT_NEG'),('OUT+','SWITCHED_7V2'),('OUT-','GND')])
ext('U2','BUCK: 7.2V IN / 5.0V OUT / 2A',[('VIN+','SWITCHED_7V2'),('VIN-','GND'),('VOUT+','+5V'),('VOUT-','GND')])
ext('U3','MOTH-5A / TA6586 / EXTERNAL',[('Vcc','SWITCHED_7V2'),('GND','GND'),('D0','D0_GPIO25'),('D1','D1_GPIO26'),('D2','D2_GPIO27'),('D3','D3_GPIO14'),('FO_1 / A1_alias','DRIVE_A1'),('BO_1 / A2_alias','DRIVE_A2'),('FO_2 / B1_alias','STEER_B1'),('BO_2 / B2_alias','STEER_B2')])
ext('P1','MOTH POWER CONNECTOR',[('1 / Vcc','SWITCHED_7V2'),('2 / GND','GND')])
ext('P2','BUCK INPUT CONNECTOR',[('1 / VIN+','SWITCHED_7V2'),('2 / VIN-','GND')])
ext('M1','DRIVE MOTOR PAIR',[('1 / A1','DRIVE_A1'),('2 / A2','DRIVE_A2')])
ext('M2','STEERING MOTOR PAIR',[('1 / B1','STEER_B1'),('2 / B2','STEER_B2')])
schematic_components=components+external
rootid=uid()
sch=[f'(kicad_sch (version 20250114) (generator "hs005-assembly") (uuid {rootid}) (paper "A2")',
     '(title_block (title "RC car controller - HS-005 assembly") (rev "A") (comment 1 "External MOTH-5A and buck; insulated jumpers shown explicitly"))','(lib_symbols']
pin_defs={}
for comp in schematic_components:
    ref=comp['ref'];kind=comp['kind'];cnt=len(comp['pins']) if kind=='external' else len(comp['holes']);sym=f'HS005:{ref}'
    h=max(5.08,(cnt-1)*2.54/2+2.54);w=12.7 if cnt>5 else 7.62
    pd=[]
    sch.append(f'(symbol {q(sym)} (pin_names (offset .5)) (in_bom yes) (on_board yes) (property "Reference" {q(ref)} (at 0 {n(h+2.54)} 0) (effects (font (size 1.27 1.27)))) (property "Value" {q(comp["value"])} (at 0 {n(-h-2.54)} 0) (effects (font (size 1.27 1.27))))')
    sch.append(f'(symbol "{ref}_0_1" (rectangle (start {-w} {n(h)}) (end {w} {n(-h)}) (stroke (width .254) (type default)) (fill (type background))))')
    sch.append(f'(symbol "{ref}_1_1"')
    for i in range(1,cnt+1):
        hh=comp['holes'][i-1] if kind!='external' else None
        py=round((cnt-1)*1.27-(i-1)*2.54,4);px=-w-5.08
        name=comp['pins'][i-1][0] if kind=='external' else (upper_labels+lower_labels)[i-1] if kind=='esp' else ('+' if i==1 else '-') if kind=='polar' else str(i)
        ptype='passive'
        sch.append(f'(pin {ptype} line (at {n(px)} {n(py)} 0) (length 5.08) (name {q(name)} (effects (font (size 1 1)))) (number {q(i)} (effects (font (size 1 1)))))')
        pd.append((i,px,py,comp['pins'][i-1][1] if kind=='external' else holes[hh][2]))
    sch.append('))');pin_defs[ref]=(pd,w,h)
sch.append(')')
positions={'U1':(60,95),'J1':(60,165),'J2':(60,195)}
for i in range(1,5): positions[f'C{i}']=(135 if i<4 else 195,45+30*((i-1)%3))
positions.update(BT1=(45,340),F1=(115,340),SW1=(185,340),U2=(280,340),U3=(390,350),M1=(510,330),M2=(510,380))
positions.update(P1=(110,385),P2=(220,385))
for i in range(1,5): positions[f'R{i}']=(195,150+22*(i-1))
for i,w in enumerate(jumps): positions[w['ref']]=(285 if i<9 else 365,40+24*(i%9))
def stext(s,p,size=1.27):
    return f'(text {q(s)} (at {xy(p)} 0) (effects (font (size {size} {size})) (justify left)) (uuid {uid()}))'
for comp in schematic_components:
    ref=comp['ref'];px,py=(round(v/1.27)*1.27 for v in positions[ref]);pd,w,h=pin_defs[ref]
    onboard='no' if comp['kind']=='external' else 'yes'
    sch.append(f'(symbol (lib_id {q("HS005:"+ref)}) (at {px} {py} 0) (unit 1) (in_bom yes) (on_board {onboard}) (dnp no) (uuid {comp["uuid"]})')
    for fld,val,yy in [('Reference',ref,py-h-2.54),('Value',comp['value'],py+h+2.54),('Footprint',f'HS005:{comp["kind"]}_{ref}',py+h+5.08)]:
        if fld=='Footprint' and comp['kind']=='external':val=''
        hide=' hide' if fld=='Footprint' else ''
        sch.append(f'(property {q(fld)} {q(val)} (at {n(px)} {n(yy)} 0) (effects (font (size 1 1)){hide}))')
    for i,*_ in pd: sch.append(f'(pin {q(i)} (uuid {uid()}))')
    sch.append(f'(instances (project "rc-car" (path "/{rootid}" (reference {q(ref)}) (unit 1)))) )')
    for i,x,y,net in pd:
        a=(px+x,py-y);b=(a[0]-5.08,a[1])
        sch.append(f'(wire (pts (xy {xy(a)}) (xy {xy(b)})) (stroke (width 0) (type default)) (uuid {uid()}))')
        sch.append(f'(label {q(net)} (at {xy(b)} 0) (effects (font (size 1 1)) (justify left bottom)) (uuid {uid()}))')
sch.extend([stext('RC CAR / HS-005 - COMPLETE ASSEMBLY IN rc-car-top.svg / .pdf',(20,15),2),stext('J2: GPIO25 -> D0; GPIO26 -> D1; GPIO27 -> D2; GPIO14 -> D3',(20,240)),stext('MOTH-5A motor power and both motor outputs stay external. Buck output: regulated 5 V / 2 A.',(20,247)),stext('D0-D3 each require 10k pulldowns to GND (R1-R4). C1/C2/C4: 5V-GND; C3: 3V3-GND. Only C4 is added 100nF, at VIN.',(20,254)),stext('16 insulated wires: W01-W15 and W18; W16/W17 omitted. Stock strips are on PCB B.Cu.',(20,261)),stext('USB: programming only; ESP32 removable from two 15-pin female headers.',(20,268)),stext('External driver: wire by D0/D1/D2/D3/GND markings, not assumed connector order.',(20,275)),stext('EXTERNAL ARCHITECTURE: BATTERY -> FUSE -> SWITCH -> MOTH Vcc AND BUCK VIN+',(20,302),2),stext('SW1: IN+ from fuse; IN- from battery -. OUT+ to driver/buck; OUT- to common load GND.',(20,398)),stext('Motor current stays outside HS-005. MOTH auxiliary 3V3/5V pins unused; no separate logic supply required.',(20,405))]);sch.extend([stext('A1/A2 and B1/B2: floating H-bridge outputs. DO NOT connect either motor terminal to common GND.',(260,408)),stext('Motor source names: FO/BO for each TA6586; A1/A2 and B1/B2 are harness aliases.',(260,401))]);sch.append(')')
(ROOT/'rc-car.kicad_sch').write_text('\n'.join(sch))
(ROOT/'rc-car.kicad_pro').write_text(json.dumps({'meta':{'filename':'rc-car.kicad_pro','version':1},'board':{'design_settings':{'defaults':{},'rules':{'min_clearance':0.15,'min_track_width':0.2},'meta':{'version':2}}}},indent=2))
with (ROOT/'wiring.csv').open('w') as f:
    wr=csv.writer(f);wr.writerow(['wire','net','from_hole','to_hole','minimum_straight_mm','recommended_cut_mm'])
    for w in jumps:
        path=wirepath(w);d=sum(math.dist(a,b) for a,b in zip(path,path[1:]))
        wr.writerow([w['ref'],w['net'],w['a'],w['b'],round(d,1),math.ceil(d+15)])
with (ROOT/'bom.csv').open('w') as f:
    wr=csv.writer(f);wr.writerow(['reference','value','holes_pin_order','notes'])
    for c in components:
        if c['kind']=='wire': continue
        wr.writerow([c['ref'],c['value'],' '.join(c['holes']),'2 x 1x15 female sockets; 25.4 mm spacing' if c['kind']=='esp' else 'pin 1 positive' if c['kind']=='polar' else ''])

# Verify actual connected-strip and jumper graph, independently of logical net names.
parent={h:h for h in holes}
def find(a):
    while parent[a]!=a: a=parent[a]
    return a
def union(a,b):
    assert holes[a][2]==holes[b][2],f'Short {a} {b}'
    parent[find(a)]=find(b)
for a,b in stock_edges: union(a,b)
for w in jumps: union(w['a'],w['b'])
for w in jumps:
    path=wirepath(w)
    for a,b in zip(path,path[1:]):
        for t in range(101):
            x=a[0]+(b[0]-a[0])*t/100;y=a[1]+(b[1]-a[1])*t/100
            assert not (x>=79.5 and 10<=y<=41.5),f'Wire crosses antenna: {w}'
used={}
for c in components:
    for h in c['holes']: used.setdefault(holes[h][2],set()).add(find(h))
assert all(len(v)==1 for v in used.values()),used
assert len(holes)==420
assert math.isclose(abs(Y['B']-Y['J']),25.4)
assert holes['B15'][2]=='+3V3' and holes['B16'][2]=='GND'
assert holes['B28'][2]=='GPIO22' and holes['B29'][2]=='GPIO23'
source_special={'VIN':'+5V','3V3':'+3V3','GND':'GND','EN':'EN','VP':'GPIO36','VN':'GPIO39',
                'RX0':'GPIO3','TX0':'GPIO1','RX2':'GPIO16','TX2':'GPIO17'}
import re
for row,labels in [('J',pinout_reference['upper']),('B',pinout_reference['lower'])]:
    for col,label in enumerate(labels,15):
        expected=source_special[label] if label in source_special else 'GPIO'+label[1:]
        actual=holes[f'{row}{col}'][2]
        gpio=re.search(r'GPIO\d+',actual)
        assert (gpio.group() if gpio else actual)==expected,(row,col,label,actual)
for c in components:
    if c['ref'] in ['C1','C2','C3','C4']:
        supply='+5V' if c['ref'] in ['C1','C2','C4'] else '+3V3'
        assert {holes[h][2] for h in c['holes']}=={supply,'GND'},c
assert [c['ref'] for c in components if c['value'].startswith('100nF')]==['C4']
for c in components:
    if c['ref']!='U1':
        assert all(holes[h][2] not in ('GPIO22','GPIO23') for h in c['holes']),f'Unexpected wiring to D22/D23: {c}'
(ROOT/'validation.txt').write_text('PASS: All 420 stock holes retained; no USB cutout.\nPASS: All component pins on each used net connected by stock copper plus explicit wires.\nPASS: No stock segment or jumper connects different nets.\nPASS: 2 x 15 socket pins, 2.54 mm pitch, 25.4 mm row separation.\nPASS: Antenna region x >= 79.5, y=10..41.5 contains no stock copper or jumper.\nPASS: J1 pin 2 -> top +5V rail -> W05 -> I15/J15 -> ESP32 VIN.\nNOTE: This graph check models installed insulated wires; KiCad DRC cannot infer conductivity of Dwgs.User lines.\n')

# A legible assembly SVG, physically scaled in mm; PDF exported from this same view.
S=['<svg xmlns="http://www.w3.org/2000/svg" width="297mm" height="210mm" viewBox="0 0 297 210">','<rect width="297" height="210" fill="white"/>']
def svtext(s,x,y,sz=2.4,color='#182534',anchor='start'):
    S.append(f'<text x="{x}" y="{y}" font-family="Arial,sans-serif" font-size="{sz}" fill="{color}" text-anchor="{anchor}">{html.escape(s)}</text>')
svtext('RC CAR CONTROLLER / HESTORE HS-005',15,14,5)
svtext('Top view • 83 × 54 mm stock board • A = lower row • 2.54 mm grid',15,21,3)
S.append('<g transform="translate(18 34) scale(2.35)">')
S.append('<polygon points="'+' '.join(f'{x},{y}' for x,y in outline)+'" fill="#edf5ed" stroke="#253c30" stroke-width=".25"/>')
for a,b in stock_edges:
    x,y=hole(a);xx,yy=hole(b);net=holes[a][2]
    col='#b4b6b2' if net.startswith('UNUSED') else '#c09b55'
    S.append(f'<path d="M{x},{y} L{xx},{yy}" stroke="{col}" stroke-width="1.4" opacity=".7"/>')
for h,(x,y,net) in holes.items():
    S.append(f'<circle cx="{x}" cy="{y}" r=".65" fill="white" stroke="#667168" stroke-width=".15"/>')
for r in 'ABCDEFGHIJ':
    if r not in 'FG':svtext(r,1.5,Y[r]+.4,1.1)
for c in range(1,31):svtext(str(c),X(c),9.4,1.1,anchor='middle')
svtext('−',1,3,1.8);svtext('+',1,5.7,1.8,'#be3030');svtext('−',1,48.8,1.8);svtext('+',1,51.5,1.8,'#be3030')
S.append('<rect x="34.5" y="11.25" width="52" height="28.3" fill="#c0d0e2" fill-opacity=".3" stroke="#325e8c" stroke-width=".25" stroke-dasharray="1,1"/>')
S.append('<rect x="79.5" y="10" width="15" height="31.5" fill="#efca92" fill-opacity=".5" stroke="#b97713" stroke-width=".25"/>')
svtext('ANTENNA',87,24,1.6,anchor='middle');svtext('NO COPPER',87,27,1.3,anchor='middle');svtext('NO WIRES',87,29,1.3,anchor='middle')
S.append('<rect x="4" y="23" width="29" height="6.5" rx=".7" fill="white" fill-opacity=".94"/>')
svtext('USB: programming only',18.5,25.5,1.4,anchor='middle')
svtext('Remove ESP32 to program',18.5,28,1.3,anchor='middle')
svtext('ESP32 / HESTORE 10044679',59,25,1.5,anchor='middle')
svtext('USB ◀',39,28,1.6)
for yy in (12.7,38.1):S.append(f'<rect x="{X(15)-1.1}" y="{yy-1.1}" width="{14*2.54+2.2}" height="2.2" fill="#222d3c"/>')
for labels,yy in [(upper_labels,16),(lower_labels,36)]:
    for c,label in enumerate(labels,15):svtext(label,X(c),yy,.85,anchor='middle')
colors={'GND':'#273541','+5V':'#cc3030','+3V3':'#a52dab','D0_GPIO25':'#078b58','D1_GPIO26':'#176dd1','D2_GPIO27':'#c17400','D3_GPIO14':'#8b41b0'}
for i,w in enumerate(jumps):
    x,y=hole(w['a']);xx,yy=hole(w['b']);color=colors[w['net']]
    path=wirepath(w);d='M'+' L'.join(f'{p[0]},{p[1]}' for p in path)
    S.append(f'<path d="{d}" fill="none" stroke="white" stroke-width=".7"/><path d="{d}" fill="none" stroke="{color}" stroke-width=".4"/>')
    tx=x*.6+xx*.4;ty=y*.6+yy*.4
    svtext(w['ref'],tx+.6,ty-.7,1.05,color)
for c in components:
    if c['kind'] in ('wire','esp'):continue
    ps=[hole(h) for h in c['holes']];center=(sum(p[0] for p in ps)/len(ps),sum(p[1] for p in ps)/len(ps))
    if c['kind'] in ('polar','cap'):
        rad=c['diam']/2;S.append(f'<circle cx="{center[0]}" cy="{center[1]}" r="{rad}" fill="#345369" stroke="#142734" stroke-width=".2"/>')
        svtext(c['ref'],center[0],center[1]+.5,1.4,'white','middle')
        if c['kind']=='polar':svtext('+',ps[0][0],ps[0][1]-1.3,1.5,'#bb1c1c','middle')
    elif c['kind']=='resistor':
        x,y=ps[0];xx,yy=ps[1]
        S.append(f'<path d="M{x},{y} L{xx},{yy}" stroke="#54606c" stroke-width=".25"/><rect x="{x-.7}" y="43" width="1.4" height="3.6" rx=".3" fill="#d9bf8e" stroke="#6b5633" stroke-width=".15"/>')
        svtext(c['ref'],x,45,.8,anchor='middle')
    else:
        for j,(x,y) in enumerate(ps,1):
            S.append(f'<rect x="{x-1}" y="{y-1}" width="2" height="2" fill="#263645"/><circle cx="{x}" cy="{y}" r=".3" fill="#d4ab56"/>')
        svtext(c['ref'],ps[0][0]-2,ps[0][1],1.3)
svtext('D0    D1    D2    D3    GND',22,44,1.2,anchor='middle')
svtext('J1: GND / +5V IN → ESP32 VIN',0,-2,1.6,'#bd2020')
S.append(f'<path d="M{X(2)},5.08 H{X(15)} V12.7" fill="none" stroke="#cc2020" stroke-width=".6"/>')
S.append('<rect x="43" y="18" width="19" height="4" rx=".5" fill="white"/>')
svtext('W05: +5V → VIN',52.5,20.7,1.5,'#bd2020','middle')
S.append(f'<path d="M43,19 L{X(15)},12.7" stroke="#bd2020" stroke-width=".3"/><circle cx="{X(15)}" cy="12.7" r="1.2" fill="none" stroke="#bd2020" stroke-width=".4"/>')
svtext('5 V / GND rails',44,52.7,1.3,anchor='middle')
S.append('</g>')
svtext('ASSEMBLY',15,170,3.5)
for i,s in enumerate(['1. Only the antenna notch remains. No USB cutout; all 420 stock holes are retained.',
                      '2. Fit 2 × 15 female sockets at J15–J29 and B15–B29. USB faces left; antenna faces right.',
                      '3. Fit capacitors and pulldowns, then the 16 jumpers W01–W15 and W18.',
                      '4. Power: J1 pin 2 (+5 V) → upper + rail → W05 → ESP32 VIN. J1 pin 1 = GND.',
                      'USB is for programming only: unplug the ESP32 from its sockets to program. Verify antenna position before cutting.']):svtext(s,15,177+i*5.2,2.7)
S.append('</svg>');(ROOT/'rc-car-top.svg').write_text('\n'.join(S))
print(f'Generated {len(holes)} stock holes, {len(jumps)} jumpers, {len(components)} components; connectivity PASS.')

# Project-local libraries keep symbol and footprint links portable.
import re
def forms(source,tag):
    pos=0
    while True:
        match=re.search(r'\('+re.escape(tag)+r'(?=\s)',source[pos:])
        if not match:return
        start=pos+match.start()
        level=0;quoted=False;escape=False
        for end in range(start,len(source)):
            c=source[end]
            if escape:escape=False;continue
            if c=='\\' and quoted:escape=True;continue
            if c=='"':quoted=not quoted
            if not quoted:
                if c=='(':level+=1
                elif c==')':
                    level-=1
                    if level==0:break
        yield source[start:end+1]
        pos=end+1
libdir=ROOT/'HS005.pretty';libdir.mkdir(exist_ok=True)
for obsolete in ['cap_C5.kicad_mod','cap_C6.kicad_mod','wire_W16.kicad_mod','wire_W17.kicad_mod']:
    (libdir/obsolete).unlink(missing_ok=True)
for fp in forms('\n'.join(pcb),'footprint'):
    name=re.search(r'\(footprint "HS005:([^"]+)"',fp).group(1)
    fp=fp.replace('"HS005:'+name+'"',q(name),1)
    fp=re.sub(r'\(at [^()]*\)','',fp,count=1)
    fp=re.sub(r'\(net \d+ "[^"]*"\)','',fp)
    (libdir/(name+'.kicad_mod')).write_text(fp)
libsymbols=list(forms('\n'.join(sch),'lib_symbols'))[0]
body=libsymbols[len('(lib_symbols'):-1]
body=re.sub(r'\(symbol "HS005:', '(symbol "',body)
(ROOT/'HS005.kicad_sym').write_text('(kicad_symbol_lib (version 20241209) (generator "hs005-assembly")\n'+body+'\n)')
(ROOT/'sym-lib-table').write_text('(sym_lib_table (lib (name "HS005") (type "KiCad") (uri "${KIPRJMOD}/HS005.kicad_sym") (options "") (descr "Project-local assembly symbols")))')
(ROOT/'fp-lib-table').write_text('(fp_lib_table (lib (name "HS005") (type "KiCad") (uri "${KIPRJMOD}/HS005.pretty") (options "") (descr "HS005 assembly footprints")))')
with (ROOT/'external-bom.csv').open('w') as f:
    wr=csv.writer(f);wr.writerow(['reference','value','external_terminal_connections'])
    for c in external:wr.writerow([c['ref'],c['value'],'; '.join(f'{pin}={net}' for pin,net in c['pins'])])
from architecture import render
render(ROOT,holes,jumps,hole)
with (ROOT/'socket-pinout.csv').open('w') as f:
    wr=csv.writer(f);wr.writerow(['socket_hole','ESP32_printed_label','net','orientation'])
    for row,labels in [('J',upper_labels),('B',lower_labels)]:
        for col,label in enumerate(labels,15):wr.writerow([f'{row}{col}',label,holes[f'{row}{col}'][2],'USB left / antenna right'])
with (ROOT/'validation.txt').open('a') as f:
    f.write('PASS: All 30 socket pin labels match HESTORE 10044679 linked pinout, page 2.\nPASS: B28/B29 are D22/D23 and have no external component/jumper connections.\nPASS: Only one added 100nF capacitor: C4 at H15 (VIN/5V) / H16 (GND); no added 100nF on 3V3.\n')
