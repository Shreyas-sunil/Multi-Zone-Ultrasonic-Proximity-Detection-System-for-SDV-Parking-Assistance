import sys, re, json
from docx import Document
from docx.shared import Pt, Inches, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.section import WD_SECTION
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

PAGES = json.load(open(sys.argv[1])) if len(sys.argv)>1 else {}
OUTF = sys.argv[2] if len(sys.argv)>2 else "/tmp/build/out6.docx"
B="/tmp/build/"
RED=RGBColor(0xC0,0x39,0x2B); TITLE_RED=RGBColor(0xC0,0x50,0x4D)

# ---------------- references (numbered by first use) ----------------
REFS = {
"ais": 'Automotive Research Association of India, "Automotive Indian Standard AIS-145," with Amendments 1 to 3, 2018 to 2019.',
"iso": 'ISO 17386:2023, "Intelligent transport systems, Manoeuvring aids for low-speed operation (MALSO), Performance requirements and test procedures," International Organization for Standardization, Geneva, 2023.',
"bosch6": 'Robert Bosch GmbH, "Ultrasonic sensors generation 6," Bosch Automotive Aftermarket fact sheet, boschaftermarket.com.',
"bosch7": 'Bosch Semiconductors, "Ultrasonic chipsets empower the next generation of AI-based parking assistance." [Online]. Available: https://www.bosch-semiconductors.com/stories-and-events/ultrasonic-chipsets-empower-the-next-generation-of-ai-based-parking-assistance/',
"elmos": 'Elmos Semiconductor SE, "Ultrasonic distance ICs," product overview, elmos.com.',
"skoda": 'ŠKODA AUTO a.s., Yeti owner\'s manual, section "Parking aid."',
"volvo": 'Volvo Car Corporation, "Park Assist," V60 Twin Engine support pages. [Online]. Available: https://www.volvocars.com/ie/support/car/v60-twin-engine/article/be1223108e392348c0a801513835093e/',
"volvo2": 'Volvo Car Corporation, "Parking sensor detection and limitations," EX30 support pages. [Online]. Available: https://volvocars.com/rs/support/car/ex30/article/47d2c97fd33effd3c0a8cc3718c999b7-59febde3b33ea265c0a8b05d064d2ece-8664b2fa77a7e089c0a8296870d1a409',
"hcsr04": 'ElecFreaks, "Ultrasonic Ranging Module HC-SR04," datasheet.',
"stm": 'STMicroelectronics, "STM32F405xx/STM32F407xx datasheet," DS8626.',
"yi": 'D. Yi, H. Jin, M. C. Kim, and S. Kim, "An ultrasonic object detection applying the ID based on spread spectrum technique for a vehicle," Sensors, vol. 20, no. 2, Art. no. 414, 2020, doi: 10.3390/s20020414.',
"park": 'G. Park, S. H. Park, and K.-R. Baek, "Frequency sweep keying CDMA for reducing ultrasonic crosstalk," Sensors, vol. 22, no. 12, Art. no. 4462, 2022, doi: 10.3390/s22124462.',
"kim": 'Y. Kim, S. Park, W. Kim, H. Lee, N. S. Kim, and J. Rhee, "An ultrasonic sensor IC for automotive parking assist with module ID detection," IEEE Sensors J., 2026, doi: 10.1109/JSEN.2026.3720536.',
"choi": 'D. I. Choi, "Device for preventing the mis-recognition of obstacle and method thereof," patent, published 19 Dec. 2013.',
"tang": 'J. Tang, L. Sun, and Z. Li, "Method and system for allowing parking sensor to resist interference," patent, 2014.',
"singh": 'R. Singh, A. Katyal, M. Kumar, K. Singh, and D. Bhola, "Removal of sonar wave interference in multi-robot system for the efficient SLAM by randomized triggering time technique," World J. Eng., 2020, doi: 10.1108/WJE-09-2019-0273.',
"shin": 'S. Shin, M.-H. Kim, and S. B. Choi, "Ultrasonic distance measurement method with crosstalk rejection at high measurement rate," IEEE Trans. Instrum. Meas., vol. 68, no. 4, Apr. 2019, doi: 10.1109/TIM.2018.2863999.',
"hoenes": 'F. Hoenes and F. Seidel, "A method for measuring the distance between an object and a motor vehicle," patent, published 29 Jan. 2010.',
"klotz": 'A. Klotz, C. Pampus, and M. Schumann, "Method and device for the detection of objects in the environment of a vehicle," patent, 2016.',
"kuc": 'R. Kuc, "Neuromorphic processing of moving sonar data for estimating passing range," IEEE Sensors J., 2007, doi: 10.1109/JSEN.2007.894138.',
"popperl": 'M. Pöpperl, R. Gulagundi, S. Yogamani, and S. Milz, "Capsule neural network based height classification using low-cost automotive ultrasonic sensors," in Proc. IEEE Intell. Veh. Symp. (IV), 2019, doi: 10.1109/IVS.2019.8813879.',
"eisele": 'J. Eisele, A. Gerlach, M. Maeder, and S. Marburg, "Convolutional neural network with data augmentation for object classification in automotive ultrasonic sensing," J. Acoust. Soc. Am., vol. 153, no. 4, p. 2447, 2023, doi: 10.1121/10.0017922.',
"almeida": 'M. Almeida and P. Bertemes-Filho, "Object classification by ultrasonic-based sensor using hybrid neural network," IEEE Sensors Lett., 2026, doi: 10.1109/LSENS.2026.3731906.',
"askari": 'H. Askaripoor, T. Mueller, and A. Knoll, "E/E Designer: A framework to design and synthesize vehicle E/E architecture," IEEE Trans. Intell. Veh., doi: 10.1109/TIV.2023.3324617.',
}
ORDER=[]
def cite(m):
    keys=[k.strip() for k in m.group(1).split(",")]
    nums=[]
    for k in keys:
        assert k in REFS, k
        if k not in ORDER: ORDER.append(k)
        nums.append(ORDER.index(k)+1)
    return ", ".join(f"[{n}]" for n in nums)
def C(t): return re.sub(r"\{([a-z0-9, ]+)\}", cite, t)

doc=Document()
st=doc.styles["Normal"]; st.font.name="Times New Roman"; st.font.size=Pt(12)
st.element.rPr.rFonts.set(qn("w:eastAsia"),"Times New Roman")
for s in ["Heading 1","Heading 2"]:
    h=doc.styles[s]; h.font.name="Times New Roman"; h.font.color.rgb=RGBColor(0,0,0); h.font.bold=True
    h.element.rPr.rFonts.set(qn("w:eastAsia"),"Times New Roman")
    rf=h.element.rPr.rFonts; rf.set(qn("w:ascii"),"Times New Roman"); rf.set(qn("w:hAnsi"),"Times New Roman")
for s_ in ["Heading 1","Heading 2","Normal"]:
    rf=doc.styles[s_].element.rPr.rFonts
    for a in ["w:asciiTheme","w:hAnsiTheme","w:eastAsiaTheme","w:cstheme"]:
        if rf.get(qn(a)) is not None: del rf.attrib[qn(a)]
    rf.set(qn("w:ascii"),"Times New Roman"); rf.set(qn("w:hAnsi"),"Times New Roman"); rf.set(qn("w:cs"),"Times New Roman")
doc.styles["Heading 1"].font.size=Pt(14); doc.styles["Heading 2"].font.size=Pt(14)

sec=doc.sections[0]
sec.page_width=Inches(8.27); sec.page_height=Inches(11.69)
sec.left_margin=Inches(1.0); sec.right_margin=Inches(0.75); sec.top_margin=Inches(1.55); sec.bottom_margin=Inches(0.85)
sec.header_distance=Inches(0.35); sec.footer_distance=Inches(0.4)
hp=sec.header.paragraphs[0]; hp.paragraph_format.left_indent=Inches(-0.55)
hp.add_run().add_picture("/tmp/up/hdr-002.png",width=Inches(7.3))
# footer page number
fp=sec.footer.paragraphs[0]; fp.alignment=WD_ALIGN_PARAGRAPH.CENTER
def field(par,instr):
    r=par.add_run(); f1=OxmlElement("w:fldChar"); f1.set(qn("w:fldCharType"),"begin"); r._r.append(f1)
    r2=par.add_run(); it=OxmlElement("w:instrText"); it.set(qn("xml:space"),"preserve"); it.text=instr; r2._r.append(it)
    r3=par.add_run(); f2=OxmlElement("w:fldChar"); f2.set(qn("w:fldCharType"),"end"); r3._r.append(f2)
    for x in (r,r2,r3): x.font.size=Pt(10)
field(fp,"PAGE")
sec.different_first_page_header_footer=False

def para(text="",align=WD_ALIGN_PARAGRAPH.JUSTIFY,indent=True,size=12,bold=False,italic=False,color=None,after=6,before=0,spacing=1.35,keep=False):
    p=doc.add_paragraph(); p.alignment=align
    pf=p.paragraph_format; pf.space_after=Pt(after); pf.space_before=Pt(before); pf.line_spacing=spacing
    if indent: pf.first_line_indent=Inches(0.5)
    if keep: pf.keep_with_next=True
    if text: rich(p,C(text),size,bold,italic,color)
    return p
def rich(p,text,size=12,bold=False,italic=False,color=None):
    # **bold** segments
    parts=re.split(r"(\*\*.+?\*\*)",text)
    for part in parts:
        if not part: continue
        b=bold
        if part.startswith("**"): part=part[2:-2]; b=True
        r=p.add_run(part); r.font.size=Pt(size); r.bold=b; r.italic=italic
        if color: r.font.color.rgb=color
    return p

HEADS=[]  # (level, text)
def h1(text):
    p=doc.add_paragraph(style="Heading 1"); p.paragraph_format.left_indent=Inches(0.5)
    if BREAK[0]: p.paragraph_format.page_break_before=True; BREAK[0]=False
    p.paragraph_format.space_before=Pt(10); p.paragraph_format.space_after=Pt(6); p.paragraph_format.keep_with_next=True
    r=p.add_run("o   "); r.font.name="Courier New"; r.font.size=Pt(12); r.bold=True
    r=p.add_run(text); r.font.size=Pt(14)
    HEADS.append((1,text))
def h2(text):
    p=doc.add_paragraph(style="Heading 2"); p.paragraph_format.space_before=Pt(8); p.paragraph_format.space_after=Pt(4)
    p.paragraph_format.keep_with_next=True
    r=p.add_run(text); r.font.size=Pt(14)
    HEADS.append((2,text))
def bullet(text,size=12):
    p=doc.add_paragraph(); pf=p.paragraph_format
    pf.left_indent=Inches(0.5); pf.first_line_indent=Inches(-0.25); pf.space_after=Pt(3); pf.line_spacing=1.5
    p.alignment=WD_ALIGN_PARAGRAPH.JUSTIFY
    r=p.add_run("•\t"); r.font.size=Pt(size)
    pf.tab_stops.add_tab_stop(Inches(0.5))
    rich(p,C(text),size)
def numbered(n,text):
    p=doc.add_paragraph(); pf=p.paragraph_format
    pf.left_indent=Inches(0.5); pf.first_line_indent=Inches(-0.3); pf.space_after=Pt(3); pf.line_spacing=1.5
    p.alignment=WD_ALIGN_PARAGRAPH.JUSTIFY
    pf.tab_stops.add_tab_stop(Inches(0.5))
    rich(p,C(f"{n}.\t"+text))

def shade(cell,hexc):
    tcPr=cell._tc.get_or_add_tcPr(); sh=OxmlElement("w:shd")
    sh.set(qn("w:val"),"clear"); sh.set(qn("w:color"),"auto"); sh.set(qn("w:fill"),hexc); tcPr.append(sh)
def set_borders(table):
    tbl=table._tbl; tblPr=tbl.tblPr; b=OxmlElement("w:tblBorders")
    for e in ["top","left","bottom","right","insideH","insideV"]:
        el=OxmlElement(f"w:{e}"); el.set(qn("w:val"),"single"); el.set(qn("w:sz"),"4"); el.set(qn("w:color"),"000000"); b.append(el)
    tblPr.append(b)
TABN=[0]
def caption_table(text):
    TABN[0]+=1
    p=doc.add_paragraph(); p.alignment=WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before=Pt(6); p.paragraph_format.space_after=Pt(4); p.paragraph_format.keep_with_next=True
    r=p.add_run(f"Table {TABN[0]}. {text}"); r.font.size=Pt(11)
    return TABN[0]
def table(rows,widths,header=True,size=10,center_cols=(),head_fill="D9E2F3"):
    t=doc.add_table(rows=len(rows),cols=len(rows[0])); set_borders(t); t.alignment=WD_TABLE_ALIGNMENT.CENTER
    t.autofit=False
    for i,row in enumerate(rows):
        for j,val in enumerate(row):
            c=t.cell(i,j); c.width=Inches(widths[j]); c.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
            p=c.paragraphs[0]; p.paragraph_format.space_after=Pt(1); p.paragraph_format.space_before=Pt(1); p.paragraph_format.line_spacing=1.0
            if j in center_cols: p.alignment=WD_ALIGN_PARAGRAPH.CENTER
            rich(p,C(str(val)),size,bold=(header and i==0))
            if header and i==0: shade(c,head_fill)
    fix_widths(t,widths)
    # repeat header row
    if header:
        trPr=t.rows[0]._tr.get_or_add_trPr(); th=OxmlElement("w:tblHeader"); th.set(qn("w:val"),"true"); trPr.append(th)
    for row in t.rows:
        trPr=row._tr.get_or_add_trPr(); cs=OxmlElement("w:cantSplit"); cs.set(qn("w:val"),"true"); trPr.append(cs)
    doc.add_paragraph().paragraph_format.space_after=Pt(2)
    return t
def fix_widths(t,widths):
    tbl=t._tbl; tblPr=tbl.tblPr
    tw=OxmlElement("w:tblW"); tw.set(qn("w:w"),str(int(sum(widths)*1440))); tw.set(qn("w:type"),"dxa")
    for e in tblPr.findall(qn("w:tblW")): tblPr.remove(e)
    tblPr.append(tw)
    lay=OxmlElement("w:tblLayout"); lay.set(qn("w:type"),"fixed"); tblPr.append(lay)
    grid=tbl.tblGrid
    for gc,w in zip(grid.findall(qn("w:gridCol")),widths): gc.set(qn("w:w"),str(int(w*1440)))
    for row in t.rows:
        for c,w in zip(row.cells,widths): c.width=Inches(w)
FIGN=[0]
def figure(path,width,cap):
    p=doc.add_paragraph(); p.alignment=WD_ALIGN_PARAGRAPH.CENTER; p.paragraph_format.keep_with_next=True
    p.add_run().add_picture(path,width=Inches(width))
    FIGN[0]+=1
    q=doc.add_paragraph(); q.alignment=WD_ALIGN_PARAGRAPH.CENTER; q.paragraph_format.space_after=Pt(8)
    r=q.add_run(f"Fig. {FIGN[0]}. {cap}"); r.font.size=Pt(11)
BREAK=[False]
def pagebreak():
    BREAK[0]=True

# ======================= TITLE PAGE =======================
def cpara(text,size,bold=False,italic=False,color=None,after=0,before=0):
    p=doc.add_paragraph(); p.alignment=WD_ALIGN_PARAGRAPH.CENTER
    if BREAK[0]: p.paragraph_format.page_break_before=True; BREAK[0]=False
    p.paragraph_format.space_after=Pt(after); p.paragraph_format.space_before=Pt(before)
    r=p.add_run(text); r.font.size=Pt(size); r.bold=bold; r.italic=italic
    if color: r.font.color.rgb=color
    return p
cpara("Master of Technology (M.Tech)",18,bold=True,before=6)
cpara("in",18,italic=True)
cpara("VLSI Design & Embedded Systems",18,bold=True,color=RGBColor(0xE0,0x00,0x00),after=26)
cpara("Advanced Embedded System Design (MVE213IA)",22,bold=True,after=26)
cpara("PBL: Preliminary Project Report on",20,bold=True,after=14)
p=cpara("",19,after=8)
r=p.add_run("“Multi-Zone Ultrasonic Proximity Detection System for SDV Parking Assistance”"); r.font.size=Pt(19); r.bold=True; r.font.color.rgb=TITLE_RED
cpara("Modelled on production vehicle parking systems",13,italic=True,after=22)
cpara("Submitted by",14,after=8)
t=doc.add_table(rows=2,cols=2); t.alignment=WD_TABLE_ALIGNMENT.CENTER; fix_widths(t,[3.0,3.0])
for i,(a,b) in enumerate([("SHREYAS S","PRADEEP S C"),("RVCE26MVE011","RVCE26MVE028")]):
    for j,v in enumerate((a,b)):
        c=t.cell(i,j); c.width=Inches(3.0); pp=c.paragraphs[0]; pp.alignment=WD_ALIGN_PARAGRAPH.CENTER
        rr=pp.add_run(v); rr.bold=True; rr.font.size=Pt(14); rr.font.color.rgb=RGBColor(0xE0,0x00,0x00)
doc.add_paragraph().paragraph_format.space_after=Pt(10)
rub=[["Criterion","Excellent (3)","Good (2)","Average (1)","Poor (0)"],
["Problem Identification & Requirement Analysis","The problem is real-world, clearly defined. Feasibility is analyzed in detail.","The problem is relevant and clearly stated. Most requirements are identified, but some lack measurable targets.","The problem is identified but generic or not well justified. Requirements are incomplete or unclear. There is little or no feasibility analysis.","The problem is not identified or is unclear. Requirements and feasibility are not addressed."]]
tt=table(rub,[1.25,1.2,1.35,1.55,1.3],size=10)
for j in range(5): tt.cell(1,j).paragraphs[0].alignment=WD_ALIGN_PARAGRAPH.CENTER
tt.cell(1,0).paragraphs[0].runs[0].bold=True
for j in range(5): tt.cell(0,j).paragraphs[0].alignment=WD_ALIGN_PARAGRAPH.CENTER
mk=doc.add_table(rows=3,cols=2); set_borders(mk); mk.alignment=WD_TABLE_ALIGNMENT.CENTER; fix_widths(mk,[2.2,2.2])
for i,(a,b) in enumerate([("Name","Marks Obtained"),("Shreyas S",""),("Pradeep S C","")]):
    for j,v in enumerate((a,b)):
        c=mk.cell(i,j); c.width=Inches(2.2); pp=c.paragraphs[0]; pp.alignment=WD_ALIGN_PARAGRAPH.CENTER
        rr=pp.add_run(v); rr.font.size=Pt(14); rr.italic=(i>0)
pagebreak()


# ======================= INDEX (top of page 2) =======================
cpara("INDEX",16,bold=True,after=10)
INDEX_ITEMS=[("1","Introduction"),("2","National and international status"),("2.1","Production system and this prototype"),("3","Problem statement"),("3.1","Requirement analysis"),("3.2","Feasibility analysis"),("4","Objectives"),("5","Methodology"),("5.1","Proposed hardware architecture"),("5.2","Sensing algorithm"),("5.3","Finite state model and validation"),("6","Research plan for the journal paper"),("7","Hardware and software requirements"),("8","Outcomes"),("","References")]
rows=[["Sl. No.","Contents","Page No."]]+[[n,t,str(PAGES.get(t,"--"))] for n,t in INDEX_ITEMS]
it=table(rows,[0.9,4.5,1.0],size=12,center_cols=(0,2))
for i,(n,tx) in enumerate(INDEX_ITEMS,1):
    if "." not in n:
        for c in it.rows[i].cells:
            for r in c.paragraphs[0].runs: r.bold=True
    else: it.cell(i,1).paragraphs[0].paragraph_format.left_indent=Inches(0.3)
pagebreak()

h1("Introduction")
para("When a driver reverses into a parking space, kerbs, bollards and low walls just behind the bumper are out of sight. Parking sensors cover this area: each sends a short 40 to 60 kHz burst, times the echo, and the car beeps faster as the obstacle gets closer. Reverse parking alert has been compulsory on new cars in India since July 2019 under AIS-145 {ais}, and ISO 17386 sets how it is tested {iso}.")
para("In a production car the sensors are only one part. A park-assist ECU decides when each sensor fires, reads the gear and wheel speed from the CAN bus, corrects for air temperature, checks each sensor for faults or blockage, and drives the chime and display {bosch6, skoda}. Production sensors also code each burst so that they ignore the sensors of a nearby car {bosch6, yi}. Low-cost HC-SR04 modules cannot: they return only the echo time {hcsr04}. This project builds a six-zone system with the same structure. An STM32F407 Discovery board {stm} is the park-assist ECU, and a second microcontroller plays the rest of the car, sending gear, wheel speed and temperature over CAN. The ECU then uses two things it already knows, how far the car has moved and when it fired each sensor, to separate real obstacles from false echoes.")

h1("National and international status")
h2("Production system and this prototype")
caption_table("Production parking system and the matching part of this prototype")
table([["Function","Production vehicle","This prototype"],
["Sensor","Sealed transducer with its own chip, 43 to 60 kHz, coded bursts {bosch6}","HC-SR04, fixed 40 kHz, echo time only {hcsr04}"],
["Park-assist ECU","Dedicated controller, up to ASIL B {bosch6}","STM32F407 Discovery with FreeRTOS"],
["Gear, wheel speed, temperature","From other ECUs over CAN","From a vehicle node over CAN"],
["Driver warning","Faster beeps, continuous tone at about 0.30 m, zone display {skoda, volvo}","Buzzer with four stages, OLED zone display"],
["Self-check","Start-up test, fault tone, blocked-sensor message {skoda}","Start-up test, 3 s fault tone, blocked-sensor check"],
],[1.5,2.6,2.3],size=9.5)
para("**International status.** Bosch's sixth-generation sensor works at 43 to 60 kHz from 0.15 m and includes blockage detection, adaptive thresholds and signal coding {bosch6}; Elmos sensor chips add coding on a DSI3 bus {elmos}. Research systems reject other cars' pulses with identity codes, reaching 97.3 % detection at 0.5 m {yi}, or with coded chips {kim}, but all need the raw transducer signal. Firing at random moments is a cheaper option used in supplier patents {choi} and on robots {singh}, but it needs several readings to confirm an obstacle. Kuc showed that the ranges from a moving sonar form a curve for a post and a straight line for a wall {kuc}, and learning methods classify obstacles from full echo waveforms {popperl, eisele}. We found no measured study that uses the wheel speed and gear already on a car's CAN bus to make time-only sensors reject interference, find blocked sensors and remember obstacles that leave the beam.")
para("**National status.** For passenger cars AIS-145 tests detection in a 0.6 m and a 1.0 m zone behind the bumper and requires at least 87 % coverage {ais}; most entry-level cars meet it with four rear sensors and a buzzer. Crowded Indian car parks put many similar sensors side by side, and air from 10 °C to 45 °C changes the speed of sound by 6.3 %, enough to put a 1 m reading 4 cm off.")

h1("Problem statement")
para("Firing six HC-SR04 modules in turn at the recommended 60 ms interval {hcsr04} takes 360 ms, during which a car at 5 km/h moves 0.5 m, while firing them together lets one sensor hear another or a nearby car. The problem is to design a six-zone park-assist ECU on an STM32F407 with unmodified HC-SR04 sensors that, like a production system, switches on from gear and speed signals on CAN, updates every zone at least six times a second, warns in four stages, keeps false warnings below 1 % with another car's sensors active, keeps warning about a low kerb after it leaves the beam, reports faulty or blocked sensors, and accepts new thresholds over CAN, as in a software-defined vehicle (SDV) {askari}.")
h2("Requirement analysis")
caption_table("Requirements with measurable targets")
table([["ID","Requirement","Target","Verification"],
["R1","Coverage and range","4 rear + 2 front-corner zones; 75 mm pole from 0.20 to 1.60 m; 90 % of points in the 0.6 m and 1.0 m zones {iso}","Pole on a 10 cm grid"],
["R2","Accuracy","±2 cm to 1 m; ±2 % to 1.6 m; 15 °C to 40 °C","Steel tape, 50 readings"],
["R3","Update rate","6 Hz per zone; 9 Hz in the closest zone under 0.6 m","Timestamps"],
["R4","False warnings","Below 1 % of scan cycles with the interfering car on","10,000 scan cycles"],
["R5","Detection","99 % detected; first warning within 300 ms","100 approaches per zone"],
["R6","Moving accuracy","Distance within 3 cm, time to contact within 20 % at 0.1 to 0.5 m/s","Trolley wheel encoder"],
["R7","Obstacle memory","0.15 m kerb tracked to the 0.30 m stop point within 5 cm","30 runs"],
["R8","Activation","On within 300 ms of reverse; off above 10 km/h","CAN log"],
["R9","Fault and blockage","Unplugged flagged in 1 s; covered in 3 s or 0.5 m of travel","Wire pulled; tape, mud"],
["R10","Calibration and resources","CRC-checked updates at cycle start; CPU 10 %, RAM 64 KB, 300 mA","Commands, map file, meter"],
],[0.45,1.3,3.1,1.45],size=9,center_cols=(0,))
h2("Feasibility analysis")
para("An echo from 2.5 m returns in 14.6 ms, but an HC-SR04 holds its echo line for up to about 38 ms when nothing returns, so each firing needs a 40 ms window plus a 0 to 15 ms random delay: a 55 ms slot. Two well-separated sensors share a slot, so three slots make a 165 ms scan cycle, or 6.1 Hz per zone (R3). An echo from another car lands at a random distance because our delay changes each time; it passes the ±3 cm motion check with a chance of about 0.35/15 = 2.3 %, so being confirmed over two more readings has a chance near 0.05 % (R4). Timers TIM3 and TIM1 capture echoes at 1 MHz (0.17 mm); the on-chip RNG, CRC unit, CAN controller, 192 KB RAM and 1 MB flash cover the rest {stm}, and the processing uses under 1 % of the 168 MHz core. Eight modules draw about 120 mA {hcsr04}, and the full bench costs about ₹7,000.")

h1("Objectives")
bullet("Build a bumper mock-up with six sensors on a motorised trolley and a CAN vehicle node for gear, wheel speed and temperature (R1, R2, R8).")
bullet("Implement random-delay pair firing with a focus mode for the closest zone (R3).")
bullet("Reject false echoes using wheel travel and the ECU's own firing delays (R4 to R6).")
bullet("Implement obstacle memory, four-stage warnings, sensor health checks and CAN calibration (R7, R9, R10).")

h1("Methodology")
h2("Proposed hardware architecture")
figure(B+"fig1_layout.png",4.6,"Sensor positions and warning zones (top view)")
para("Fig. 1 shows the sensor layout and Fig. 2 the hardware. Four rear sensors sit 0.50 m above the floor on a bumper board, 0.40 to 0.45 m apart, with two more at the front corners. The board rides on a trolley along a 3 m track. A Blue Pill vehicle node reads a wheel encoder, a P/R/D gear switch and a DS18B20 and sends them on CAN, as the ABS, gearbox and body ECUs do in a real car. An Arduino Nano with two HC-SR04 modules plays a second car parked alongside.")
figure(B+"fig2_block.png",5.3,"Hardware block diagram with pin assignment")
h2("Sensing algorithm")
para("**Pair firing:** {RL, RCR}, {RCL, RR} and {FL, FR} fire in turn, each sensor after a 0 to 15 ms delay from the on-chip RNG. **Distance:** d = c(T)·t/2 with c(T) = 331.3 + 0.606T m/s, T from CAN. **Motion check:** while reversing by Δs (wheel travel on CAN), a fixed obstacle can only come closer by 0 to Δs, so other readings are held as suspect. **Firing-delay check:** a real echo does not depend on when we fired; a pulse from another car shifts by 17 cm per millisecond of delay, so readings that follow our delay are rejected. **Tracking:** an alpha-beta filter gives closing speed and time to contact. **Obstacle memory:** a 0.15 m kerb drops out of the beam at about 1.3 m, so a confirmed obstacle that disappears while the car moves towards it is kept and its distance reduced by wheel travel. **Health check:** no echo after three triggers means a fault; an unchanged short reading over 0.3 m of travel means a blocked sensor. A small classifier trained on logged runs is compared with these rules.")
h2("Finite state model and validation")
para("The system state machine (Fig. 3a) covers self-test, standby, active (reverse gear, 10 km/h or less), degraded (one sensor lost) and failed modes, with a 3 s fault tone as on production cars {skoda}. Each zone (Fig. 3b) moves through FAR (1.60 m rear, 1.20 m front {skoda}), NEAR (1.0 m) and CLOSE (0.6 m), matching the AIS-145 zones {ais}, and STOP (0.30 m, continuous tone {volvo}), with 5 cm hysteresis. CAN message 0x3A0 reports zone stages every 50 ms. Bench tests follow ISO 17386 {iso} and Table 2, with the trolley encoder as the reference.")
figure(B+"fig4_fsm.png",5.6,"(a) System state machine, (b) zone warning stages with hysteresis")

h1("Research plan for the journal paper")
para("The paper will claim that echo times plus the gear and wheel-speed signals every car already carries let a microcontroller ECU reject other cars' pulses, detect blocked sensors and remember low obstacles without coded sensors. Eight scenes (wall, pole, kerb, angled wall, interfering car at 0.5 to 2 m, covered sensor, pulled wire, outdoor car park) are run 30 times at 0.1, 0.3 and 0.5 m/s with five firmware versions, from sequential firing to the full method, and the classifier is tested on scenes it was not trained on. Results are given with 95 % confidence intervals, a repeat with sealed JSN-SR04T sensors tests generality, and the data set and firmware are released. Targets: IEEE Sensors Journal or IEEE Transactions on Instrumentation and Measurement.")

h1("Hardware and software requirements")
caption_table("Hardware")
table([["Item","Qty","Purpose"],
["STM32F407G-DISC1 Discovery board","1","Park-assist ECU"],
["HC-SR04 / JSN-SR04T ultrasonic module","8 / 2","Six zones, interfering car / generality test"],
["STM32F103 Blue Pill, Arduino Nano","1 each","Vehicle node, interfering car"],
["SN65HVD230 CAN transceiver","2","Two-node CAN bus"],
["SSD1306 OLED, buzzer, DS18B20, CP2102","1 each","Display, chime, temperature, logging"],
["Wheel encoder, geared motor, driver, trolley","1 set","Moving tests with reference distance"],
],[3.0,0.9,2.4],size=9,center_cols=(1,))
para("**Software:** STM32CubeIDE, HAL/LL drivers, FreeRTOS, Python 3 with scikit-learn, and Git.",indent=False)

h1("Outcomes")
bullet("A six-zone prototype that behaves like a production parking system, with gear and speed activation, four warning stages, chime, display, CAN status and fault checks.")
bullet("A measured comparison of five firmware versions against Table 2, an open data set, and a journal submission.")
para("**Learning outcomes for the course:** timer capture, FreeRTOS, CAN, I²C, UART and FSM design on a Cortex-M4 MCU.",indent=False)

h1("References")
for i,k in enumerate(ORDER,1):
    p=doc.add_paragraph(); pf=p.paragraph_format
    pf.left_indent=Inches(0.45); pf.first_line_indent=Inches(-0.45); pf.space_after=Pt(1); pf.line_spacing=1.0
    pf.tab_stops.add_tab_stop(Inches(0.45))
    r=p.add_run(f"[{i}]\t{REFS[k]}"); r.font.size=Pt(9.5)
doc.core_properties.author="Shreyas S, Pradeep S C"
doc.core_properties.title="Multi-Zone Ultrasonic Proximity Detection System for SDV Parking Assistance"
doc.save(OUTF)
json.dump([t for _,t in INDEX_ITEMS],open(B+"index_items.json","w"))
print("saved",OUTF)
