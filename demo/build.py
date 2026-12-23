import re,json,sys
import os;src=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src')+'/'
font=open(src+'font.h').read(); web=open(src+'web.h').read()
codes={'G_AE':'Ä','G_OE':'Ö','G_UE':'Ü','G_SZ':'ß','G_DEG':'°'}
glyphs={}
for m in re.finditer(r"\{('(?:\\'|[^'])'|G_\w+),\s*(\d),\s*\"([01]+)\"\}",font):
    k=m.group(1)
    ch=codes[k] if k.startswith('G_') else k[1:-1].replace("\\'","'")
    glyphs[ch]=[int(m.group(2)),m.group(3)]
css=re.search(r'CSS\[\] = R"CSS\((.*?)\)CSS"',web,re.S).group(1)
main=re.search(r'MAIN_HTML\[\] = R"HTML\((.*?)\)HTML"',web,re.S).group(1)
main=main.replace('%ID%','800b').replace('%VER%','0.6.0').replace('%NAME%','Pixel-Uhr').replace('%HOST%','pixeluhr')
sim=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'sim.js')).read().replace('__FONT__',json.dumps(glyphs,ensure_ascii=False))
banner='<p class="muted" style="background:#25262b;border-radius:12px;padding:10px 14px">Demo im Browser: So sieht die Seite auf der Uhr aus (pixeluhr.local). Alles funktioniert hier nur zum Ausprobieren, an keine echte Uhr angeschlossen.</p>'
main=main.replace('<link rel="stylesheet" href="/style.css">','<meta name="claude:search" content="Demo der Einstellungsseite einer selbstgebauten LED-Pixel-Uhr mit 32x8 Punkten. Man tippt einen eigenen Text, wählt Farben für Text und Uhrzeit und sieht die Anzeige live in einer simulierten Punktmatrix. Dunkles, schlichtes Handy-Layout wie eine Geräte-Webseite."><style>'+css+'</style>')
main=main.replace('<main>','<main>'+banner,1)
qrjs=re.search(r'R"QR\((.*?)\)QR"',open(src+'qr.h').read(),re.S).group(1)
main=main.replace('<script>','<script>'+qrjs+'\n</script><script>'+sim+'\n',1)
main=main.replace("if(confirm('WLAN-Daten löschen und neu einrichten?'))","")
main=main.replace('<!doctype html>','<!DOCTYPE html>')
open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'index.html'),'w').write(main)
print(len(glyphs))
