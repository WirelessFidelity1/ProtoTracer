"""Isolated face concepts, never imported by the simulator or firmware.

Run with --show for a selectable desktop demo, or without arguments to render
the comparison PNG. The captured baseline is the real simulator's 64x32 panel.
All concept geometry below uses panel pixel coordinates, not image generation.
"""
from pathlib import Path
import argparse
import math
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
NAMES = ['CURRENT — reference', 'HEART EYES', 'DROOL', 'SMUG', 'SLEEPY', 'STAR EYES']
NOTES = [
    'Actual simulator panel; unchanged nose and zigzag mouth.',
    'Wide filled heart replaces only the eye. Original mouth and nose.',
    'Original eye/mouth, with a short cyan drip from the raised lip.',
    'Narrow slanted eye. Original zigzag smile; no new cartoon mouth.',
    'Closed angular eyelid. No Z icons or extra facial decorations.',
    'Filled five-point eye. Original mouth and nose stay in place.',
]


def baseline():
    # Reproducible saved pixel baseline, independent of subsequent simulator runs.
    return Image.open(HERE / 'baseline.png').convert('RGB')


def face(index):
    image = baseline()
    if index in (0, 2):
        result = image.copy()
    else:
        # Supersample only new geometry to approximate triangle edge coverage.
        result = image.resize((256, 128), Image.Resampling.NEAREST)
        d = ImageDraw.Draw(result)
        d.rectangle((24*4, 0, 56*4, 14*4), fill='black')
        if index == 1:
            vertices = [(27,5),(29,3),(33,2),(37,3),(40,6),(43,3),
                        (47,2),(51,3),(53,5),(52,8),(40,14),(29,8)]
        elif index == 3:
            vertices = [(26,5),(54,10),(50,13),(43,13),(35,11),(29,8),
                        (34,8),(40,10),(48,11),(50,10),(29,7)]
        elif index == 4:
            vertices = [(27,6),(36,10),(46,10),(54,7),(51,10),(45,12),
                        (36,12),(29,9)]
        else:
            vertices = []
            for point in range(10):
                angle = -math.pi/2 + point*math.pi/5
                radius = 1 if point%2 == 0 else 0.45
                vertices.append((40+13*radius*math.cos(angle),
                                 7+7*radius*math.sin(angle)))
        d.polygon([(round(x*4),round(y*4)) for x,y in vertices], fill=(255,0,0))
        result = result.resize((64,32), Image.Resampling.LANCZOS)
        # Preserve the real pixels outside the edited eye, without resampling.
        result.paste(image.crop((0,15,64,32)),(0,15))
        result.paste(image.crop((0,0,24,15)),(0,0))
        result.paste(image.crop((57,0,64,15)),(57,0))
    if index == 2:
        d = ImageDraw.Draw(result)
        d.line([(46,24),(46,28),(45,30)], fill=(0,220,255), width=2)
        d.point((45,31), fill=(0,220,255))
    return result


def font(size):
    return ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf', size)


def pair(index, scale=6):
    panel = face(index)
    result = Image.new('RGB',(128*scale+18,32*scale),(10,13,18))
    result.paste(panel.resize((64*scale,32*scale),Image.Resampling.NEAREST),(0,0))
    mirror = panel.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    result.paste(mirror.resize((64*scale,32*scale),Image.Resampling.NEAREST),(64*scale+18,0))
    return result


def comparison():
    sheet = Image.new('RGB',(1636,970),(12,17,27))
    draw = ImageDraw.Draw(sheet)
    draw.text((22,12),'CODE-RENDERED FACE STUDIES — 64 × 32 PER PANEL',font=font(26),fill='white')
    draw.text((22,50),'Same captured nose, mouth and panel layout. Eye changes only, except the drool overlay. Demo only.',
              font=font(18),fill=(170,195,205))
    for index,name in enumerate(NAMES):
        x=22+(index%2)*812; y=94+(index//2)*286
        draw.text((x,y),f'{index}. {name}',font=font(23),fill=(220,235,245))
        sheet.paste(pair(index),(x,y+39))
        draw.text((x,y+240),NOTES[index],font=font(16),fill=(170,195,205))
    draw.text((22,945),'Prototype raster geometry; not added to the face picker or firmware.',font=font(16),fill=(170,195,205))
    sheet.save(HERE/'comparison.png')
    # Eye variants preserve every original nose and mouth pixel.
    original=baseline()
    for index in (1,3,4,5):
        assert face(index).crop((0,15,64,32)).tobytes()==original.crop((0,15,64,32)).tobytes()
    return sheet


def show():
    from PIL import ImageTk
    import tkinter as tk
    from tkinter import ttk
    root=tk.Tk();root.title('ProtoTracer — isolated face concept demo')
    root.configure(bg='#0c111b');root.geometry('1100x530')
    mode=tk.StringVar(value=NAMES[0])
    ttk.Label(root,text='Concept preview only — does not modify faces or settings').pack(pady=12)
    picker=ttk.Combobox(root,textvariable=mode,values=NAMES,state='readonly',width=35)
    picker.pack(pady=8)
    canvas=tk.Label(root,bg='#0c111b');canvas.pack(pady=25)
    note=ttk.Label(root);note.pack()
    def update(*_):
        index=NAMES.index(mode.get())
        photo=ImageTk.PhotoImage(pair(index,8))
        canvas.configure(image=photo);canvas.image=photo
        note.configure(text=NOTES[index])
    picker.bind('<<ComboboxSelected>>',update)
    update();root.mainloop()


if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--show',action='store_true')
    args=parser.parse_args();comparison()
    if args.show:show()
