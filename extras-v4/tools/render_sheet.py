import sys; sys.path.insert(0,"tools")
from render_lib import vis, draw_line, length, HAS_RAQM, FONT
from PIL import Image, ImageDraw, ImageFont
f=ImageFont.truetype(FONT,34); lf=ImageFont.truetype(FONT,14)
SENT=["مرحبا بكم في عالم الجدة","جامعة النهرين – كلية هندسة المعلومات",
 "الأستاذ مصطفى علي عبدالكريم","موعد المحاضرة الساعة 10:30 صباحا",
 "لديك 15 رسالة جديدة من WhatsApp","Bluetooth متصل بنسبة 85%",
 "Hello مصطفى كيف حالك اليوم؟","التاريخ 2026/12/12 والوقت 07:30 AM",
 "السلام عليكم ورحمة الله وبركاته","وزارة التعليم العالي والبحث العلمي"]
pad=18; lh=54; W=940; H=pad*2+30+lh*len(SENT)
img=Image.new("RGB",(W,H),(255,255,255)); d=ImageDraw.Draw(img)
d.text((pad,6),f"GAE engine output drawn with BiDi/shaping OFF (raqm={HAS_RAQM}); NOT G2 hardware",font=lf,fill=(120,120,130))
y=pad+26
for s in SENT:
    draw_line(d,(0,y),vis(s),f,(0,0,0),right_x=W-pad); y+=lh
img.save("screenshots/test_sentences_desktop.png"); print("sheet",img.size)
