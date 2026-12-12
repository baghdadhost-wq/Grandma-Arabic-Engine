import sys; sys.path.insert(0,"tools")
from render_lib import vis, draw_line, HAS_RAQM, FONT
from PIL import Image, ImageDraw, ImageFont
f=ImageFont.truetype(FONT,36); lf=ImageFont.truetype(FONT,15)
cases=[("percent stays 85%","النسبة 85% مكتملة"),
       ("brackets (ناجح) arabic","النتيجة (ناجح) اليوم"),
       ("brackets (OK) english","قال (OK) تمام"),
       ("harakat attached","مَرْحَبًا بِكُمْ في العالَمِ"),
       ("mixed + digits","لديك 15 رسالة من WhatsApp")]
W=940; lh=58; H=40+lh*len(cases)
img=Image.new("RGB",(W,H),(20,20,26)); d=ImageDraw.Draw(img)
d.text((16,8),f"GAE v3 fixes — engine output, BiDi/shaping OFF (raqm={HAS_RAQM}); NOT G2 hardware",font=lf,fill=(150,150,160))
y=36
for label,s in cases:
    d.text((16,y+8),label,font=lf,fill=(120,170,140))
    draw_line(d,(0,y),vis(s),f,(236,236,242),right_x=W-16); y+=lh
img.save("screenshots/v2_fixes_desktop.png"); print("bugs",img.size)
