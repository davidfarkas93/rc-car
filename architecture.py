"""Compose a self-contained A3 system wiring / perfboard assembly drawing."""
import html, re

def render(root, holes, jumps, hole):
    original=(root/'rc-car-top.svg').read_text()
    group=original[original.index('<g transform='):original.index('</g>')+4]
    group=re.sub(r'transform="[^"]+"','transform="translate(160 90) scale(1.55)"',group,count=1)
    group=re.sub(r'<text\b[^>]*>J1: GND /.*?</text>','',group)
    # Retain the board-only enlargement as an additional assembly view.
    (root/'rc-car-board.svg').write_text(original)
    out=['<svg xmlns="http://www.w3.org/2000/svg" width="420mm" height="297mm" viewBox="0 0 420 297">',
         '<rect width="420" height="297" fill="white"/>',
         '<style>text{font-family:Arial,sans-serif;fill:#1e2d3e}.small{font-size:2.6px}</style>',group]
    def txt(s,x,y,size=3,color='#1e2d3e',anchor='start',bold=False):
        out.append(f'<text x="{x}" y="{y}" font-size="{size}" style="fill:{color}" text-anchor="{anchor}" font-weight="{"bold" if bold else "normal"}">{html.escape(s)}</text>')
    def rect(x,y,w,h,fill='#f3f6fa',stroke='#65758a'):
        out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="1.5" fill="{fill}" stroke="{stroke}" stroke-width=".4"/>')
    drawn_wires=[]
    def wire(points,color='#20252b',width=.6):
        drawn_wires.append(points)
        d='M'+' L'.join(f'{x},{y}' for x,y in points)
        out.append(f'<path d="{d}" fill="none" stroke="white" stroke-width="{width+.8}" stroke-linejoin="round"/>')
        out.append(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linejoin="round"/>')
    def dot(p,color='#20252b',r=.9):
        out.append(f'<circle cx="{p[0]}" cy="{p[1]}" r="{r}" fill="{color}"/>')
    def terminal(x,y,label,side='left'):
        out.append(f'<circle cx="{x}" cy="{y}" r=".9" fill="white" stroke="#34455a" stroke-width=".4"/>')
        txt(label,x+2 if side=='left' else x-2,y+.9,2.5,anchor='start' if side=='left' else 'end')
    def board(h):
        x,y=hole(h);return (160+1.55*x,90+1.55*y)
    red='#c52929';black='#252a30'
    txt('RC CAR — COMPLETE ELECTRICAL ARCHITECTURE',12,13,6,bold=True)
    txt('7.2 V NiMH • fused and switched motor supply • regulated 5.0 V / 2 A logic supply',12,21,3.4)
    txt('HS-005 top view | ESP32 HESTORE 10044679 | USB left / antenna right',160,83,2.8)

    # External motor-current harness: nowhere through the perfboard.
    wire([(70,50),(85,50)],red,1.5)
    wire([(110,50),(125,50)],red,1.5)
    wire([(185,50),(198,50),(198,75),(45,75),(45,208)],red,1.5)
    wire([(60,75),(60,110),(75,110)],red,1.1)
    dot((60,75),red)
    wire([(15,55),(8,55),(8,26),(120,26),(120,60),(125,60)],black,1.5)
    wire([(185,60),(192,60),(192,80),(50,80),(50,185)],black,1.5)
    wire([(8,185),(207,185)],black,1.5);dot((50,185))
    wire([(75,128),(68,128),(68,185)],black,1.1);dot((68,185))
    wire([(85,185),(85,208)],black,1.5);dot((85,185))
    wire([(130,128),(135,128),(135,185)],black,.7);dot((135,185))
    # Separate low-current 5V/GND pair from buck to J1.
    b5=board('TP2');bg=board('TN2')
    wire([(130,110),(152,110),(152,b5[1]),b5],red,.65)
    wire([bg,(145,bg[1]),(145,185)],black,.65);dot((145,185))
    # Four thin logic wires, each explicitly lands at a numbered J2 hole.
    signals=[('D0','GPIO25','A5','#078b58'),('D1','GPIO26','A6','#176dd1'),('D2','GPIO27','A7','#c17400'),('D3','GPIO14','A8','#8b41b0')]
    for i,(name,gpio,h,color) in enumerate(signals):
        p=board(h);lane=170+2*i;cx=116+2*i;target=216+6*i
        wire([p,(p[0],lane),(cx,lane),(cx,target),(110,target)],color,.38)
        txt(f'{i+1} {name}',p[0]+.7,161+i*1.5,2,color)
    p=board('A9')
    wire([p,(207,p[1]),(207,185)],black,.4);dot((207,185))
    txt('5 GND → common GND',209,177,2.5)
    # Reversing motor outputs use thick paired leads. Neither is common GND.
    wire([(110,248),(140,248),(140,224),(155,224)],red,1.35)
    wire([(110,256),(144,256),(144,236),(155,236)],black,1.35)
    wire([(45,260),(45,284),(225,284),(225,252),(230,252)],red,1.35)
    wire([(75,260),(75,288),(222,288),(222,264),(230,264)],black,1.35)

    # Enclosures and terminals sit over their terminating wire ends.
    rect(15,35,55,30,'#fcf0e4')
    txt('BT1 / BATTERY',42.5,42,3.5,anchor='middle',bold=True)
    txt('7.2 V NiMH',42.5,49,4,anchor='middle')
    terminal(70,50,'+',side='right');terminal(15,55,'−')
    txt('battery connector',42.5,61,2.6,anchor='middle')
    rect(85,35,25,30,'#fff6e5')
    txt('F1 / FUSE',97.5,43,3,anchor='middle',bold=True)
    txt('rating TBD*',97.5,60,2.6,anchor='middle')
    wire([(85,50),(110,50)],red,1.5)
    rect(91,47.5,13,5,'white',red)
    rect(125,30,60,36,'#eef3f8')
    txt('SW1 / PSM20V11A',155,36,3,anchor='middle',bold=True)
    txt('Latching module / 3.3–20 V / 11 A max',155,41,2.4,anchor='middle')
    terminal(125,50,'IN+');terminal(125,60,'IN−')
    terminal(185,50,'OUT+','right');terminal(185,60,'OUT−','right')
    out.append('<circle cx="155" cy="50" r="3.3" fill="#b5413c" stroke="#34455a" stroke-width=".4"/>')
    txt('Push: ON / OFF',155,61,2.6,anchor='middle')
    txt('7.2 V OUT',201,51,2.7,red,bold=True)
    txt('Battery − → IN− only',30,24,2.5)
    txt('OUT− → load GND',100,85,2.6)
    txt('Direct switched battery feed to driver Vcc',48,71,2.7,red)
    txt('PHYSICAL CONNECTORS',220,32,3.5,bold=True)
    for y,s in [(38,'J1 = 5V logic input from buck: 1 GND, 2 +5V'),
                (43,'J2 = MOTH control: 1 D0, 2 D1, 3 D2, 4 D3, 5 GND'),
                (48,'P1 = MOTH power: 1 +7.2V (Vcc), 2 GND'),
                (53,'P2 = buck input: 1 +7.2V (VIN+), 2 GND (VIN−)'),
                (58,'M1 = drive motor pair: 1 A1, 2 A2'),
                (63,'M2 = steering motor pair: 1 B1, 2 B2')]:txt(s,220,y,2.6)

    rect(75,88,55,52,'#e9f3fc')
    txt('U2 / BUCK CONVERTER',102.5,95,3,anchor='middle',bold=True)
    txt('7.2 V IN',102.5,101,3.2,anchor='middle')
    txt('5.0 V OUT / 2 A',102.5,106,3.3,anchor='middle',bold=True)
    terminal(75,110,'VIN+');terminal(75,128,'VIN−')
    terminal(130,110,'VOUT+','right');terminal(130,128,'VOUT−','right')
    txt('non-isolated; shared GND',102.5,137,2.5,anchor='middle')
    rect(64,106,8,27,'white')
    txt('P2',68,103,2.9,anchor='middle',bold=True)
    terminal(68,110,'')
    terminal(68,128,'')
    txt('1 +',68,115,2.2,anchor='middle');txt('2 −',68,133,2.2,anchor='middle')
    txt('+5 V → J1.2 → rail → W05 → ESP32 VIN',152,87,2.7,red)
    txt('J1.1 / GND',146,92,2.5)

    rect(15,208,95,52,'#f0edf8')
    txt('U3 / MOTH-5A',62.5,218,4,anchor='middle',bold=True)
    txt('TA6586 / EXTERNAL DRIVER',62.5,225,2.9,anchor='middle')
    txt('CHANNEL A = DRIVE',62.5,231,2.9,anchor='middle')
    txt('CHANNEL B = STEERING',62.5,236,2.9,anchor='middle')
    txt('Aux. 3V3 / 5V header pins: NC',62.5,242,2.4,anchor='middle')
    terminal(45,208,'Vcc (7.2V)');terminal(85,208,'GND','right')
    for i,(name,*_) in enumerate(signals):terminal(110,216+6*i,name,'right')
    terminal(110,248,'A1*','right');terminal(110,256,'A2*','right')
    terminal(45,260,'B1*');terminal(75,260,'B2*')
    txt('P1 / MOTH POWER',65,196,3,anchor='middle',bold=True)
    rect(40,198,50,7,'white')
    terminal(45,202,'1 +7.2V');terminal(85,202,'2 GND','right')
    txt('No separate 5 V logic feed required',15,268,2.6)
    txt('* Motor 1/2 outputs: FO/BO in TA6586 datasheet.',15,273,2.4)
    txt('A1/A2, B1/B2 are harness aliases, not supplier pin names.',15,278,2.3)

    rect(155,212,65,35,'#fff1e5')
    txt('M1 / DRIVE MOTOR PAIR',187.5,220,3.2,anchor='middle',bold=True)
    txt('Channel A',187.5,233,3.3,anchor='middle')
    terminal(155,224,'A1');terminal(155,236,'A2')
    rect(149,220,4,20,'white');terminal(151,224,'');terminal(151,236,'')
    txt('1',151,229,2,anchor='middle');txt('2',151,241,2,anchor='middle')
    rect(230,240,65,35,'#fff1e5')
    txt('M2 / STEERING MOTOR PAIR',262.5,248,3.1,anchor='middle',bold=True)
    txt('Channel B',262.5,261,3.3,anchor='middle')
    terminal(230,252,'B1');terminal(230,264,'B2')
    rect(224,248,4,20,'white');terminal(226,252,'');terminal(226,264,'')
    txt('1',226,257,2,anchor='middle');txt('2',226,269,2,anchor='middle')
    rect(153,252,67,26,'#fff4e5','#be8a43')
    txt('FLOATING H-BRIDGE OUTPUTS',156,257,2.6,bold=True)
    txt('A1/A2 and B1/B2 are floating pairs,',156,262,2.6)
    txt('not ground-referenced motor returns.',156,266,2.6)
    txt('DO NOT connect either motor terminal',156,271,2.6,bold=True)
    txt('to common GND.',156,275,2.6,bold=True)
    txt('LOAD GND / OUT−',10,181,3.1,bold=True)
    txt('SW1 OUT− • buck VIN− / VOUT− • board / ESP32 GND • MOTH GND',155,194,2.7)
    txt('Motor current returns through the external black harness.',155,200,2.7)
    txt('ESP32: VIN = 5V; 3V3 comes from its onboard regulator.',155,205,2.7)
    txt('Motor leads reverse polarity; black A2/B2 leads are NOT common GND.',150,294,2.7)

    # All construction data is on the same page; no CSV lookup is needed.
    rect(313,30,98,257,'#fafbfc','#9ba8b6')
    txt('CAPACITORS / CONNECTIONS',317,37,3.4,bold=True)
    caps=[('C1','1000 µF / 16 V','5V–GND: J4 (+), J6 (−)'),
          ('C2','470 µF / 16 V','5V–GND: J10 (+), J12 (−)'),
          ('C3','10 µF / 25 V','3V3–GND: C12 (+), C11 (−)'),
          ('C4','100 nF / VIN decoupling','5V–GND: H15 (VIN), H16 (GND)')]
    for i,(ref,val,conn) in enumerate(caps):
        y=44+i*9.5
        txt(f'{ref} = {val}',317,y,3,bold=True)
        txt(conn,317,y+3.7,2.7)
    txt('Only one added 100 nF: C4 near VIN.',317,87,2.8)
    txt('No added 100 nF capacitors on 3V3.',317,92,2.8)
    txt('DevKit onboard decoupling remains.',317,97,2.7)
    txt('J1 / 5V LOGIC INPUT FROM BUCK',317,106,3.1,bold=True)
    txt('1 = GND (TN2); 2 = +5V (TP2) → VIN',317,111,2.8)
    txt('J2 / MOTH CONTROL HEADER',317,119,3.1,bold=True)
    for i,(name,gpio,h,col) in enumerate(signals):
        txt(f'{i+1}. {name} = {gpio}, hole {h}',317,124+4*i,2.7,col)
    txt('5. GND, hole A9 → common GND',317,140,2.7)
    txt('D0/D1 → drive A; D2/D3 → steering B',317,145,2.6)
    txt('INSULATED JUMPERS / SOLDER ENDS',317,153,3.1,bold=True)
    for i,w in enumerate(jumps):
        net=w['net'].split('_')[0]
        txt(f'{w["ref"]}  {w["a"]} → {w["b"]}   {net}',317,158+3.25*i,2.6)
    txt('TP/TN = top +5V/GND rail holes',317,219,2.5)
    txt('BP/BN = bottom +5V/GND rail holes',317,223,2.5)
    txt('D0–D3 EACH require 10k to GND (R1–R4)',317,230,2.7,bold=True)
    txt('Row C, cols 5–8 → BN5–BN8',317,234,2.4)
    txt('R1–R4 lead span: 12.7 mm.',317,238,2.4)
    txt('Two 15-pin female sockets:',317,245,2.9,bold=True)
    txt('J15–J29 and B15–B29; 25.4 mm apart',317,249,2.5)
    txt('Each A–E and F–J column is one strip.',317,256,2.5)
    txt('Wires crossing are insulated; dots join.',317,260,2.5)
    txt('Thick red/black = motor-current wiring.',317,267,2.5)
    txt('Thin colors = logic; thin red = regulated 5V.',317,271,2.5)
    txt('* Fuse: select for motor stall current and',317,279,2.5)
    txt('  wire ratings; install near battery positive.',317,283,2.5)
    txt('Antenna faces outward: no copper or wires underneath. Keep battery/motor harness left of board.',160,183,2.6)
    out.append('</svg>')
    drawing='\n'.join(out)
    (root/'rc-car-top.svg').write_text(drawing)
    (root/'rc-car-architecture.svg').write_text(drawing)

    # The module in its ON state conducts IN+ to OUT+ and IN- to OUT-.
    # Both terminals are wired through it; no assumption about which leg is switched.
    harness=list(drawn_wires)
    drawn_wires.extend([[(125,50),(185,50)],[(125,60),(185,60)]])
    ports={'J1':[bg,b5],'J2':[board(h) for h in ['A5','A6','A7','A8','A9']],
           'P1':[(45,202),(85,202)],'P2':[(68,110),(68,128)],
           'M1':[(151,224),(151,236)],'M2':[(226,252),(226,264)]}
    def connectivity(paths):
        vertices=set(p for path in paths for p in path)|set(p for pins in ports.values() for p in pins)
        parent={p:p for p in vertices}
        def find(p):
            while parent[p]!=p:p=parent[p]
            return p
        def union(a,b):parent[find(a)]=find(b)
        for path in paths:
            for a,b in zip(path,path[1:]):
                for p in vertices:
                    cross=(p[0]-a[0])*(b[1]-a[1])-(p[1]-a[1])*(b[0]-a[0])
                    if abs(cross)<1e-7 and min(a[0],b[0])-1e-7<=p[0]<=max(a[0],b[0])+1e-7 and min(a[1],b[1])-1e-7<=p[1]<=max(a[1],b[1])+1e-7:union(a,p)
        return lambda a,b:find(a)==find(b)
    connected=connectivity(drawn_wires)
    outside=connectivity(harness)
    assert not outside((125,50),(185,50)), 'External wire bypasses module positive path'
    assert not outside((125,60),(185,60)), 'External wire bypasses module return path'
    assert connected((70,50),(75,110)) and connected((70,50),(45,208))
    for p in [(75,128),(130,128),bg,board('A9'),(85,208)]:assert connected((15,55),p)
    assert connected((130,110),b5)
    assert not connected((130,110),(45,208))
    assert not connected((70,50),(15,55))
    for i,(_,_,h,_) in enumerate(signals):assert connected(board(h),(110,216+6*i))
    for a,b in [((110,248),(155,224)),((110,256),(155,236)),((45,260),(230,252)),((75,260),(230,264))]:assert connected(a,b)
    for ref in ['P1','P2']:
        assert connected(ports[ref][0],(185,50))
        assert connected(ports[ref][1],(185,60))
    for ref,outputs in [('M1',[(110,248),(110,256)]),('M2',[(45,260),(75,260)])]:
        for pin,output in zip(ports[ref],outputs):
            assert connected(pin,output)
            assert not connected(pin,(185,60)),f'{ref} motor terminal grounded'
    with (root/'validation.txt').open('a') as f:
        f.write('PASS: External harness does not bypass either PSM20V11A input/output path.\n')
        f.write('PASS: P1/P2 physical power connector pins connected to OUT+/OUT-; M1/M2 pairs connected to their driver outputs without common-GND connections.\n')
        f.write('PASS: Battery -> fuse -> PSM20V11A IN+; battery negative -> IN-.\nPASS: PSM20V11A OUT+ -> driver Vcc and buck VIN+; OUT- -> common LOAD ground.\nPASS: Drawn battery -> fuse -> module -> driver and buck power flow with module ON.\nPASS: Drawn buck 5V -> J1; all load-side grounds common through module OUT-.\nPASS: Four drawn J2 control connections and both motor output pairs connected.\nPASS: Motor supply and regulated 5V remain separate; no battery power-to-ground short.\n')
