import sys, re, json
from docx import Document
from docx.shared import Pt, Inches, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.section import WD_SECTION
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

PAGES = json.load(open(sys.argv[1])) if len(sys.argv)>1 else {}
OUTF = sys.argv[2] if len(sys.argv)>2 else "/tmp/build/out.docx"
B="/tmp/build/"
RED=RGBColor(0xC0,0x39,0x2B); TITLE_RED=RGBColor(0xC0,0x50,0x4D)

# ---------------- references (numbered by first use) ----------------
REFS = {
"ais": 'Automotive Research Association of India, "Automotive Indian Standard AIS-145," with Amendments 1 to 3, 2018 to 2019. [Online]. Available: https://hmr.araiindia.com/Control/AIS/7242019120513PMAIS_145_F.pdf',
"iso": 'ISO 17386:2023, "Intelligent transport systems, Manoeuvring aids for low-speed operation (MALSO), Performance requirements and test procedures," International Organization for Standardization, Geneva, 2023.',
"bosch6": 'Robert Bosch GmbH, "Ultrasonic sensors generation 6," Bosch Automotive Aftermarket fact sheet. [Online]. Available: https://www.boschaftermarket.com/xrm/media/images/services/news_3/23_1_ultrasonic_sensors_generation_6/factsheet_bosch_uss6_en.pdf',
"bosch7": 'Bosch Semiconductors, "Ultrasonic chipsets empower the next generation of AI-based parking assistance." [Online]. Available: https://www.bosch-semiconductors.com/stories-and-events/ultrasonic-chipsets-empower-the-next-generation-of-ai-based-parking-assistance/',
"elmos": 'Elmos Semiconductor SE, "Ultrasonic distance ICs," product overview. [Online]. Available: https://www.elmos.com/produkte/sensor-ics/ultrasonic-distance-ic.html',
"skoda": 'ŠKODA AUTO a.s., Yeti owner\'s manual, section "Parking aid." [Online]. Available: https://www.manualslib.com/manual/793647/Skoda-Yeti.html?page=107',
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

def para(text="",align=WD_ALIGN_PARAGRAPH.JUSTIFY,indent=True,size=12,bold=False,italic=False,color=None,after=6,before=0,spacing=1.5,keep=False):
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

# ======================= INDEX =======================
cpara("INDEX",16,bold=True,after=10)
INDEX_ITEMS=[
 ("1","Introduction",["Introduction"]),
 ("2","National and international status",["National and international status"]),
 ("2.1","How parking sensors work in a production vehicle",["How parking sensors work in a production vehicle"]),
 ("2.2","International status",["International status"]),
 ("2.3","National status",["National status"]),
 ("3","Problem statement",["Problem statement"]),
 ("3.1","Requirement analysis",["Requirement analysis"]),
 ("3.2","Feasibility analysis",["Feasibility analysis"]),
 ("4","Objectives",["Objectives"]),
 ("5","Methodology",["Methodology"]),
 ("5.1","Proposed hardware architecture",["Proposed hardware architecture"]),
 ("5.2","Sensing and processing steps",["Sensing and processing steps"]),
 ("5.3","Vehicle network (CAN) messages",["Vehicle network (CAN) messages"]),
 ("5.4","Finite state model and validation",["Finite state model and validation"]),
 ("6","Research plan for the journal paper",["Research plan for the journal paper"]),
 ("7","Hardware and software requirements",["Hardware and software requirements"]),
 ("8","Outcomes",["Outcomes"]),
 ("","References",["References"]),
]
rows=[["Sl. No.","Contents","Page No."]]
for n,tx,_ in INDEX_ITEMS:
    rows.append([n,tx,str(PAGES.get(tx,"--"))])
it=table(rows,[0.9,4.6,1.0],size=12,center_cols=(0,2))
for i,(n,tx,_) in enumerate(INDEX_ITEMS,1):
    if "." not in n:
        for c in it.rows[i].cells:
            for r in c.paragraphs[0].runs: r.bold=True
    else:
        it.cell(i,1).paragraphs[0].paragraph_format.left_indent=Inches(0.3)
pagebreak()

# ======================= 1 INTRODUCTION =======================
h1("Introduction")
para("When a driver reverses into a parking space, the area just behind the bumper is out of sight. Bollards, kerbs, low walls and small children standing close to the car fall inside this blind area. Parking sensors cover it. Each sensor sends a short burst of sound at 40 to 60 kHz, times the echo, and the car beeps faster as the obstacle gets closer. Reverse parking alert has been compulsory on new cars in India since July 2019 under AIS-145 {ais}, and ISO 17386 sets how these systems are tested {iso}.")
para("A production parking system is more than a row of distance sensors. A park-assist control unit (ECU) decides which sensor fires and when, reads the selected gear and the wheel speed from the vehicle network (CAN), corrects for air temperature, checks every sensor for faults or blockage, and drives the chime and the display {bosch6, skoda, volvo}. Production sensors also put a code on each burst so that a sensor recognises its own echo and ignores the sensors of a car parked alongside {bosch6, yi, kim}. Low-cost modules such as the HC-SR04 cannot do this. They send a fixed 40 kHz burst and give back a single pulse whose width is the echo time {hcsr04}.")
para("This project builds a six-zone parking assist system that follows the structure of a production system. An STM32F407 Discovery board {stm} acts as the park-assist ECU and drives four rear and two front-corner HC-SR04 sensors. A second microcontroller plays the rest of the car: it sends the gear position, wheel speed and outside temperature over CAN, exactly as the gearbox, brake and body ECUs do in a real vehicle. The question we study is how much of the behaviour of a production system can be recovered in software when the sensors themselves cannot be coded. Our answer is to use two things the ECU already knows: how far the car has moved, and when it fired each sensor. A real obstacle behaves consistently with both; an echo from another car does not.")

# ======================= 2 STATUS =======================
h1("National and international status")
h2("How parking sensors work in a production vehicle")
para("Table 1 lists the parts of a production parking system and the part of this prototype that plays the same role. The point of the table is that every function in our design has a counterpart in a real car, and the differences are stated openly.")
caption_table("Production parking system and the matching part of this prototype")
table([["Function","Production vehicle","This prototype"],
["Sensor","Sealed piezo transducer with its own chip; frequency 43 to 60 kHz, range 0.15 m up to 2.5, 4.5 or 5.5 m depending on version {bosch6}","HC-SR04 module, fixed 40 kHz, about 0.02 to 4 m {hcsr04}; only echo time is available"],
["Telling own echo from others","Coded bursts in the sensor chip {bosch6, elmos}","Random firing delay and checks against the car's own motion (Section 5.2)"],
["Sensor wiring","Two- or three-wire bus to the ECU, e.g. DSI3 or LIN {elmos}; newest chips send raw echo data over a 1.16 Mbit/s bus {bosch7}","Separate trigger and echo wires to timer pins"],
["Park-assist ECU","Dedicated controller; safety rated up to ASIL B in recent versions {bosch6}","STM32F407 Discovery board running FreeRTOS"],
["Gear, wheel speed, outside temperature","Received from other ECUs over CAN","Sent over CAN by a vehicle node (STM32F103) with a wheel encoder, gear switch and DS18B20"],
["Driver warning","Chime that beeps faster as distance falls, continuous tone at about 0.30 m, display with zones {skoda, volvo}","Buzzer with four beep rates and a continuous tone below 0.30 m; OLED shows the zones"],
["Self-check","Start-up test, fault tone, blocked-sensor (dirt, ice, snow) message {skoda, volvo2}","Start-up test, 3 s fault tone, blocked and faulty sensor detection"],
["Activation","Reverse gear switches the rear sensors on; low-speed use only {skoda, volvo2}","Reverse gear or front button, and wheel speed of 10 km/h or less"],
],[1.35,2.55,2.55],size=9.5)
h2("International status")
para("**Production sensors.** Bosch's sixth-generation sensor works between 43 and 60 kHz, measures from 0.15 m, and lists blindness (blockage) detection, adaptive thresholds and signal coding as standard features {bosch6}. Its newest chipset moves the echo processing out of the sensor and sends the raw signal to a central controller {bosch7}. Elmos sensor chips offer DSI3, LIN and point-to-point interfaces between 30 and 125 kHz, with signal coding on the DSI3 parts {elmos}.")
para("**Coding against crosstalk.** Yi et al. give each sensor an identity code (a 7-bit Barker code for near obstacles and a 31-bit Gold code for far ones) and reach detection rates of 97.3 % at 0.5 m and 94.5 % at 2 m {yi}. Park et al. use frequency-sweep keying so that overlapping codes can still be told apart {park}. Kim et al. put module identification into a parking sensor chip {kim}. All three need access to the raw transducer signal, which a low-cost module does not give.")
para("**Timing instead of coding.** Patents from parking-sensor suppliers fire each sensor at a random moment and compare two readings, so that a pulse from another vehicle shows up at different distances while a real obstacle does not {choi, tang}. Singh et al. used random trigger times on mobile robots and improved map quality by 64.8 % {singh}, and Shin et al. use chaotic pulse positions with a sampled receiver {shin}. A random delay alone needs several readings to confirm an obstacle, which slows the warning.")
para("**Using several sensors and the vehicle's motion.** Production ECUs combine the direct echo of one sensor with the cross echo heard by its neighbour to place an obstacle across the bumper {hoenes}, and track echoes over time to throw out ground reflections {klotz}. Kuc showed that the series of ranges from a sonar moving past an object has a different shape for a post than for a flat surface {kuc}.")
para("**Machine learning on ultrasonic echoes.** Pöpperl et al. classify obstacle height from automotive sensor data with 99 % validation accuracy at 0.2 ms run time {popperl}. Eisele et al. classify seven object types from raw echo signals with 90.1 % accuracy in the laboratory but only 66.4 % on an outdoor car park {eisele}. Almeida and Bertemes-Filho tap the analogue echo of an HC-SR04 and reach 97.1 % on seven indoor objects {almeida}. These studies use the full echo waveform; none uses only the echo time together with the vehicle's own motion.")
para("**Gap.** Published low-cost systems either change the sensor hardware (codes, raw signals) or treat each sensor reading on its own. Every production ECU has the wheel speed and gear on its CAN bus, yet in our search we did not find a measured study that uses this information on time-of-flight-only modules to reject other vehicles' pulses, detect blocked sensors and keep warning about obstacles that have dropped out of the beam. This project fills that gap.")
h2("National status")
para("AIS-145 made reverse parking alert compulsory for new M and N category vehicles in India {ais}. For passenger cars (Annexure 6) the test zones are 0.6 m (Rear-1) and 1.0 m (Rear-2) behind the bumper, the first 0.2 m is not tested, and a sensor system must cover at least 87 % of each area {ais}. Most entry-level cars meet this with four rear sensors and a buzzer, which is the layout we copy. Indian conditions add two problems. Crowded parking areas put many cars with similar 40 to 50 kHz sensors side by side, so interference is common. Air temperature from 10 °C to 45 °C changes the speed of sound from 337 m/s to 359 m/s, a 6.3 % change; without correction, an obstacle at 1 m on a 45 °C afternoon reads about 4 cm off.")

# ======================= 3 PROBLEM =======================
h1("Problem statement")
para("Low-cost ultrasonic modules give only an echo time. They cannot tell their own echo from a pulse sent by another vehicle, they cannot report that they are blocked by mud, and they lose sight of a low kerb as the bumper approaches it. Firing six of them one after another at the recommended 60 ms interval {hcsr04} takes 360 ms per round, during which a car reversing at 5 km/h moves 0.5 m.")
para("The problem is to design a six-zone parking assist ECU on an STM32F407 board with unmodified HC-SR04 sensors that behaves like a production system: it switches on from the gear and speed signals on CAN, refreshes every zone at least six times a second, warns in four stages matched to the ISO 17386 and AIS-145 test zones, keeps false warnings below 1 % with another vehicle's sensors active nearby, keeps warning about a low obstacle after it leaves the beam, and reports faulty or blocked sensors. All thresholds must be changeable over CAN without reflashing, as in a software-defined vehicle (SDV) {askari}.")
h2("Requirement analysis")
para("Table 2 gives each requirement a measurable target and a test. Distances and speeds come from the standards and owner's manuals cited, and the prototype is tested at the ISO 17386 test speeds of 0.3 m/s and 0.5 m/s {iso}.")
caption_table("Requirements with measurable targets")
table([["ID","Requirement","Target","Verification"],
["R1","Coverage","4 rear and 2 front-corner zones; a 75 mm pole detected from 0.20 to 1.60 m (rear) and 1.20 m (front); at least 90 % of test points detected in the 0.6 m and 1.0 m rear areas and 0.5 m corner areas {iso} (AIS-145 asks for 87 %)","Pole on a 10 cm grid, 20 readings per point"],
["R2","Static accuracy","±2 cm up to 1 m; ±2 % up to 1.6 m; holds from 15 °C to 40 °C","Steel tape and laser distance meter, 50 readings per point"],
["R3","Refresh rate","Every zone at least 6 updates/s; the zone with the closest obstacle at least 9 updates/s when it is under 0.6 m","Timestamps in the log"],
["R4","False warnings","Below 1 % of scan cycles (worst zone below 2 %) with the interfering car firing at 0.5 to 2 m","10,000 scan cycles per test"],
["R5","Detection","At least 99 % of approaches give the correct stage; first warning within 300 ms of the pole entering the FAR zone","100 approaches per zone"],
["R6","Accuracy while moving","Distance error within 3 cm; time-to-contact error within 20 % at 0.1 to 0.5 m/s","Trolley wheel encoder as reference"],
["R7","Obstacle memory","A 0.15 m kerb keeps the warning going after it leaves the beam; distance error at the 0.30 m stop point within 5 cm","30 runs"],
["R8","Activation","Rear zones on within 300 ms of selecting reverse; system off above 10 km/h","CAN log"],
["R9","Fault and blockage","Unplugged sensor flagged within 1 s; covered sensor flagged within 3 s or 0.5 m of travel; no false fault in 1 h of normal use","Wire pulled; sensor covered with tape and wet mud"],
["R10","Warning latency","Buzzer, display and CAN updated within 20 ms of a stage change","Timestamped outputs"],
["R11","Run-time calibration","Thresholds changed over CAN or UART, checked by CRC, applied at the start of the next scan cycle; old values kept if the check fails","Valid and corrupted commands"],
["R12","Resources","CPU load at most 10 %, RAM at most 64 KB, supply current at most 300 mA","Map file, run-time statistics, meter"],
],[0.45,1.2,3.1,1.7],size=9.5,center_cols=(0,))
h2("Feasibility analysis")
para("**Timing.** At 20 °C sound travels at 343 m/s, so an echo from 2.5 m returns in 14.6 ms. An HC-SR04 keeps its echo line high for up to about 38 ms when nothing comes back, so each firing needs a 40 ms listening window. Adding a random delay of 0 to 15 ms gives a 55 ms slot. Two sensors far enough apart fire in the same slot, so the six sensors need three slots, or 165 ms per scan cycle: 6.1 updates per second per zone (R3). When an obstacle comes within 0.6 m, the pair that sees it fires in every other slot, giving 9.1 updates per second in that zone. At the ISO 17386 test speed of 0.3 m/s {iso}, the car moves 3.3 cm between two readings of the closest zone, and the ECU fills the gap by subtracting the wheel travel reported every 10 ms on CAN.")
para("**Interference.** A pulse from another car arrives at a time unrelated to our trigger. Because our firing delay changes by up to 15 ms from one reading to the next, such a pulse lands at a random apparent distance. The motion check accepts a reading only inside a window of ±3 cm, which is 0.35 ms of echo time. The chance that a false pulse lands inside this window is about 0.35/15, or 2.3 % per reading, so the chance that it passes two more readings and gets confirmed is about 0.05 %. This supports the 1 % target in R4 with a wide margin, before any learned classifier is added.")
para("**Hardware.** Timers TIM3 and TIM1 capture both edges of six echo lines at 1 MHz, which resolves 1 µs, or 0.17 mm of range. The F407 has a hardware random number generator, a CRC unit, two CAN controllers, 192 KB of RAM and 1 MB of flash {stm}. Every signal fits on pins that the Discovery board leaves free (Fig. 2).")
para("**Processing load.** Each scan cycle produces six readings. The checks, the tracking filter and a small classifier take a few thousand operations per cycle, well under 1 % of a 168 MHz Cortex-M4F, so the 10 % CPU target (R12) leaves room for logging and CAN.")
para("**Power and cost.** Each HC-SR04 draws about 15 mA {hcsr04}; eight modules take 120 mA. With the board, display and transceiver the total stays under 300 mA. All parts are common and the full bench costs about ₹7,000 (Table 7), which two students can fund.")
para("**Risks.** HC-SR04 clones differ in their no-echo timeout and in sensitivity; we will measure our own modules before fixing the slot length. A 0.15 m kerb may not be detected at all if the beam points too high, so the sensors are mounted on adjustable brackets. If the trolley drive cannot hold a steady 0.5 m/s, the encoder still gives the true speed, so the reference data stay valid.")

# ======================= 4 OBJECTIVES =======================
h1("Objectives")
bullet("Build a bumper mock-up with four rear and two front-corner sensors on a motorised trolley, and a CAN vehicle node that sends gear, wheel speed and temperature (R1, R2, R8).")
bullet("Implement a production-style firing schedule with random delays and a focus mode for the closest zone (R3).")
bullet("Reject other vehicles' pulses using the car's own motion and its own firing times (R4, R5).")
bullet("Implement tracking, time to contact, obstacle memory and four-stage warnings (R6, R7, R10).")
bullet("Implement the sensor health monitor, system state machine and CAN calibration service (R9, R11, R12).")
bullet("Measure the system against a sequential baseline and publish the results and the data set in a journal (Section 6).")

# ======================= 5 METHODOLOGY =======================
h1("Methodology")
h2("Proposed hardware architecture")
para("Fig. 1 shows where the sensors sit. Four rear sensors are mounted 0.50 m above the floor on a 1.4 m wide board that stands in for the rear bumper, about 0.40 to 0.45 m apart, which is close to the spacing on a small hatchback. Two sensors cover the front corners, where a car most often scrapes a pillar while turning out of a space. The bumper board rides on a trolley driven by a geared DC motor along a 3 m straight track, so every test run starts from a known point at a known speed.")
figure(B+"fig1_layout.png",6.2,"Sensor positions and warning zones (top view)")
para("Fig. 2 shows the electronics. Each echo line passes through a resistor divider (5 V to 3.3 V) to a timer capture pin, and each trigger is a plain output pin. The vehicle node, an STM32F103 Blue Pill, counts pulses from an encoder on the trolley wheel, reads a three-position gear switch (P, R, D) and a DS18B20 temperature sensor, and sends all three on CAN at 500 kbit/s, the way the ABS, gearbox and body ECUs feed a real park-assist ECU. A separate Arduino Nano with two HC-SR04 modules plays a second car parked alongside. It fires on its own clock and knows nothing about our timing, which is the situation in a real car park.")
figure(B+"fig2_block.png",6.4,"Hardware block diagram with pin assignment")
h2("Sensing and processing steps")
para("Fig. 3 shows the eight steps that run in every scan cycle. Steps 3, 4 and 7 are the ones that use the car's own motion or its own firing times; they are the research contribution.")
figure(B+"fig3_chain.png",6.4,"Processing steps in one scan cycle")
numbered(1,"**Fire a pair with a random delay.** The sensors form three pairs that are far apart: {RL, RCR}, {RCL, RR} and {FL, FR}. One pair fires per 55 ms slot. Before each trigger the ECU waits a delay of 0 to 15 ms taken from the on-chip random number generator, and stores it.")
numbered(2,"**Echo time to distance.** d = c(T)·t/2, with c(T) = 331.3 + 0.606·T m/s and T the outside temperature received on CAN.")
numbered(3,"**Motion check.** Between two readings of the same sensor the car has moved Δs, taken from the wheel travel counter on CAN. A fixed obstacle can only come closer by between 0 and Δs while reversing. A new reading outside this range (plus ±3 cm for noise) is held as suspect. A moving object such as a walking person is accepted after three readings that agree with each other.")
numbered(4,"**Firing-delay check.** Over the last eight readings the ECU fits the measured distance against its own random delay. A real echo does not depend on when we fired, so the slope is near zero. A pulse from another car moves by 17 cm for every millisecond of delay, so its slope is near −0.17 m/ms and it is rejected. In plain words: if a reading moves when we change our own firing time, it is not a real object.")
numbered(5,"**Track.** An alpha-beta filter per zone, driven by wheel speed, gives a smoothed distance and closing speed. Time to contact is distance divided by closing speed.")
numbered(6,"**Shape and position.** When two neighbouring sensors both see an object, the ECU solves for its position across the bumper. As the car moves, a pole beside the path gives a curved series of distances while a wall gives a straight one {kuc}; the ECU fits both shapes and keeps the better one.")
numbered(7,"**Obstacle memory.** A sensor 0.50 m high whose beam edge points 15° below horizontal loses sight of a 0.15 m kerb at about 1.3 m. If a confirmed obstacle disappears while the car keeps moving towards it, the ECU keeps it as a remembered obstacle and reduces its distance by the wheel travel. The memory is cleared when the car drives 0.5 m away from it or is put in P.")
numbered(8,"**Warning.** Each zone moves through the stages of Fig. 4(b). The chime follows the nearest zone, with a higher pitch for the front than for the rear, as on production cars {skoda}. The zone stages and distances are sent on CAN every 50 ms.")
para("**Sensor health monitor.** Running beside steps 1 to 4, the monitor marks a sensor NO ECHO if its echo line does not rise after three triggers (wire or power fault), BLOCKED if it keeps reporting the same very short distance while the wheel encoder shows more than 0.3 m of travel (tape, mud, ice), and INTERFERED if more than 30 % of its readings fail steps 3 and 4 over 2 s. NO ECHO and BLOCKED make the zone unavailable and start the 3 s fault tone, the same alert production cars give {skoda}.")
para("**Learned classifier.** A small model decides for each track whether it is a real obstacle, another car's pulse or floor clutter. Its inputs are eight numbers already computed in steps 3 to 6: the mean and spread of the motion-check error, the firing-delay slope, the hit ratio, agreement with the neighbouring sensor, range, closing speed and its steadiness. It is trained in Python on labelled logs from the trolley runs (the scene is known, so labels come for free) and runs on the ECU as integer arithmetic. It is compared with the hand-set rules of steps 3 and 4, and it is kept only if it does better on scenes it was not trained on.")
h2("Vehicle network (CAN) messages")
para("The CAN messages follow production practice: periodic messages with a rolling counter and checksum so that a receiver can spot a lost or stuck message, and a separate request and response pair for calibration. Table 3 lists them.")
caption_table("CAN messages (500 kbit/s, 11-bit identifiers)")
table([["ID","Sender","Period","Content"],
["0x1A0","Vehicle node","10 ms","Gear (P/R/N/D), wheel speed (mm/s), wheel travel counter (mm), rolling counter, checksum"],
["0x1A1","Vehicle node","1 s","Outside temperature (0.1 °C)"],
["0x3A0","Park-assist ECU","50 ms","Distance per zone (cm), warning stage per zone, closest zone, time to contact"],
["0x3A1","Park-assist ECU","500 ms and on change","Sensor status (OK, NO ECHO, BLOCKED, INTERFERED), system mode, fault code"],
["0x6F0 / 0x6F1","Tester / ECU","On request","Calibration: parameter number, new value, CRC; reply with accepted or rejected"],
],[1.0,1.2,1.2,3.05],size=9.5,center_cols=(0,2))
h2("Finite state model and validation")
para("The system state machine (Fig. 4a) covers start-up, self-test, standby, active, degraded and failed modes. The self-test fires every sensor once at ignition-on. The system goes active only in reverse gear (or with the front button pressed) and at 10 km/h or less. One lost sensor puts the system in degraded mode, where its zone is shown as unavailable and the other zones keep working. Two neighbouring rear sensors lost, or no vehicle message for 100 ms, puts it in failed mode with one long tone. Each zone (Fig. 4b) moves through CLEAR, FAR, NEAR, CLOSE and STOP. The rear FAR stage starts at 1.60 m and the front at 1.20 m, matching the distances quoted in production owner's manuals {skoda}; NEAR and CLOSE start at the 1.0 m and 0.6 m AIS-145 test zones {ais}; and STOP at 0.30 m gives a continuous tone as on production cars {skoda, volvo}. A zone also moves one stage closer when time to contact drops below 1.5 s. It moves back only when the distance clears the limit by 5 cm, so the chime does not flicker at a boundary.")
figure(B+"fig4_fsm.png",6.4,"(a) System state machine, (b) zone warning stages with hysteresis")
para("Bench tests follow Table 2 and the ISO 17386 procedure {iso}: the pole is placed on a grid for coverage (R1), the trolley approaches at 0.1, 0.3 and 0.5 m/s for the moving tests (R5 to R7), and the interfering car is switched on and off for R4. The wheel encoder and a steel tape give the reference distance in every run.")

# ======================= 6 RESEARCH PLAN =======================
h1("Research plan for the journal paper")
para("The working title of the paper is **\"Motion-aware interference rejection, blockage detection and obstacle memory for low-cost multi-zone ultrasonic parking assistance on a microcontroller ECU.\"** The claim is narrow and testable: using only echo times plus the gear and wheel-speed signals that every car already carries, a microcontroller ECU can approach the interference rejection of coded sensors and add two production functions (blocked-sensor detection and obstacle memory) that published low-cost systems lack. Table 4 lists the research questions.")
caption_table("Research questions and the measurement that answers each")
table([["RQ","Question","Hypothesis","Measured by"],
["RQ1","How far do the motion check and firing-delay check cut false warnings from another car's sensors?","Below 1 % of scan cycles, against more than 10 % for plain pair firing","Ghost rate with the interfering car at 0.5, 1 and 2 m"],
["RQ2","Does random-delay pair firing keep detection fast while raising the update rate?","6.1 updates/s per zone (2.2 times sequential) with no loss of detection","Update rate, detection rate, first-warning delay"],
["RQ3","Does obstacle memory stop missed warnings for low obstacles?","Missed STOP warnings on a 0.15 m kerb fall from most runs to none","Distance error at the 0.30 m stop point"],
["RQ4","Can a blocked or dead sensor be found from echo times and wheel travel alone?","Detected within 3 s or 0.5 m, with no false alarm in 1 h","Time to detection, false-alarm count"],
["RQ5","Does a small learned classifier beat the hand-set rules on scenes it has not seen?","Fewer ghosts at the same detection rate","Leave-one-scene-out test"],
],[0.45,1.95,1.95,1.95],size=9.5,center_cols=(0,))
para("**Contributions.** (1) A production-style firing schedule for stock modules with random delays and a focus mode, with a closed-form update-rate and false-acceptance analysis. (2) The firing-delay test, which turns the ECU's own random delay into an interference detector at no hardware cost. (3) Wheel-travel based blocked-sensor detection and obstacle memory, measured against ground truth. (4) An open data set of every echo time, firing delay, wheel travel, temperature and scene label, with the firmware, so that reviewers and other groups can repeat the results.")
caption_table("Test scenes")
table([["Scene","Set-up","Purpose"],
["S1","Flat wall square to the bumper","Accuracy, wall shape"],
["S2","75 mm pole at centre and at 0.4 m offset","Coverage, position, pole shape"],
["S3","0.15 m kerb (wooden beam)","Obstacle memory"],
["S4","Wall at 30° to the bumper","Weak echoes, cross paths"],
["S5","Interfering car at 0.5, 1 and 2 m, firing every 50 to 70 ms","False warnings"],
["S6","One sensor covered with tape, then wet mud","Blocked-sensor detection"],
["S7","One echo wire pulled during a run","Fault detection and degraded mode"],
["S8","Outdoor car park, morning and afternoon (about 20 °C to 40 °C)","Temperature and real floor clutter"],
],[0.7,3.4,2.35],size=9.5,center_cols=(0,))
para("**Baselines and ablation.** Every scene is run with five versions of the firmware on the same hardware: B0 sequential firing (one sensor every 60 ms), B1 pair firing with no checks, B2 pair firing with a random delay and a three-reading agreement rule, B3 the full method of Section 5.2, and B4 the full method with the learned classifier. Removing one check at a time from B3 shows what each step contributes.")
para("**Runs and statistics.** Each scene is run 30 times at 0.1, 0.3 and 0.5 m/s. Detection and false-warning rates are given with 95 % Wilson intervals, paired versions are compared with McNemar's test, and the classifier is tested with leave-one-scene-out cross-validation so that it is never scored on a scene it was trained on.")
para("**Generalisation.** Reviewers will ask whether the results hold beyond the HC-SR04. The method uses only echo time and vehicle signals, so we repeat S2, S5 and S6 with two JSN-SR04T modules, which use a single sealed transducer like a car's parking sensor.")
para("**Target journals.** IEEE Sensors Journal and IEEE Transactions on Instrumentation and Measurement are the first choices, since both publish measurement-driven automotive sensing papers {kim, shin}; Measurement (Elsevier) is the third. Quartile rankings change every year, so we will confirm each journal's current SJR quartile before submission.")
caption_table("Work plan")
table([["Weeks","Work","Result"],
["1 to 2","Measure HC-SR04 timeouts and beam; build trolley, bumper board and vehicle node","Slot length fixed; rig ready"],
["3 to 5","Firing schedule, distance, CAN messages, state machines","B0, B1, B2 running"],
["6 to 8","Motion check, firing-delay check, tracking, obstacle memory, health monitor","B3 running"],
["9 to 11","Scenes S1 to S8 with all versions; data set","Logged and labelled runs"],
["12 to 13","Classifier training and on-board test (B4); JSN-SR04T runs","Final results"],
["14 to 16","Paper writing, figures, data and code release","Journal submission"],
],[0.9,3.85,1.7],size=9.5,center_cols=(0,))

# ======================= 7 HW/SW =======================
h1("Hardware and software requirements")
h2("Hardware")
caption_table("Hardware")
table([["Item","Qty","Purpose","Est. cost (₹)"],
["STM32F407G-DISC1 Discovery board","1","Park-assist ECU and debugger","2,500"],
["HC-SR04 ultrasonic module","8","Six zones, two for the interfering car","800"],
["JSN-SR04T waterproof ultrasonic module","2","Generalisation test","700"],
["STM32F103C8 (Blue Pill)","1","Vehicle node","350"],
["Arduino Nano","1","Interfering car","300"],
["SN65HVD230 CAN transceiver","2","Two-node CAN bus","300"],
["SSD1306 OLED, buzzer, DS18B20","1 each","Display, chime, temperature","400"],
["Slotted wheel encoder, geared DC motor, motor driver, trolley parts","1 set","Moving tests with reference distance","1,000"],
["CP2102 USB-UART adapter","1","Logging and commands","200"],
["Resistors, brackets, wiring, plywood","1 lot","Dividers and mounting","500"],
["Total","","","about 7,050"],
],[2.75,0.6,2.1,1.0],size=9.5,center_cols=(1,3))
h2("Software")
para("STM32CubeIDE with HAL and LL drivers, FreeRTOS, Python 3 (logging, analysis, scikit-learn for the classifier, export to C), and Git for version control.",indent=True)

# ======================= 8 OUTCOMES =======================
h1("Outcomes")
bullet("A six-zone bench prototype that behaves like a production parking system: gear and speed activation, four warning stages, chime, display and CAN status.")
bullet("Firmware for random-delay pair firing, motion and firing-delay checks, obstacle memory and sensor health monitoring, with all thresholds adjustable over CAN.")
bullet("A measured comparison of five firmware versions on identical hardware against Table 2, and an open data set.")
bullet("A journal paper submitted to IEEE Sensors Journal or IEEE Transactions on Instrumentation and Measurement.")
h2("Learning outcomes for the course")
para("Timer input capture, FreeRTOS task design, CAN messaging with counters and checksums, I²C, UART, finite state machine design, sensor diagnostics and small on-device classifiers on a Cortex-M4 microcontroller.")

# ======================= REFERENCES =======================
h1("References")
for i,k in enumerate(ORDER,1):
    p=doc.add_paragraph(); pf=p.paragraph_format
    pf.left_indent=Inches(0.5); pf.first_line_indent=Inches(-0.5); pf.space_after=Pt(4); pf.line_spacing=1.15
    pf.tab_stops.add_tab_stop(Inches(0.5))
    r=p.add_run(f"[{i}]\t{REFS[k]}"); r.font.size=Pt(11)
unused=[k for k in REFS if k not in ORDER]
if unused: print("UNUSED",unused)
doc.core_properties.author="Shreyas S, Pradeep S C"
doc.core_properties.title="Multi-Zone Ultrasonic Proximity Detection System for SDV Parking Assistance"
doc.save(OUTF)
json.dump([t for _,t,_ in INDEX_ITEMS],open(B+"index_items.json","w"))
print("saved",OUTF)
