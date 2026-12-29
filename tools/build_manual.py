#!/usr/bin/env python3
"""Build the offline manual and measured CPU chart, stdlib only. No synthetic data."""
import argparse,csv,html,json,math,platform,re
from pathlib import Path

def read_measurements(path):
    with Path(path).open(encoding='utf-8-sig',newline='') as f: rows=list(csv.DictReader(f))
    seen=set()
    for r in rows:
        for k in ('type','voices','rate','buffer'): r[k]=int(r[k])
        for k in ('mean_percent','p99_percent','max_percent','peak'): r[k]=float(r[k])
        if r['type'] not in range(1,26) or r['voices'] not in (1,8) or r['rate']!=48000 or r['buffer']!=128: raise ValueError('unsupported benchmark conditions')
        if any(not math.isfinite(r[k]) or r[k]<0 for k in ('mean_percent','p99_percent','max_percent','peak')): raise ValueError('invalid measurement')
        if r['mean_percent']>r['max_percent'] or r['p99_percent']>r['max_percent']: raise ValueError('invalid timing order')
        key=(r['type'],r['voices'],r['profile'])
        if key in seen: raise ValueError('duplicate measurement')
        seen.add(key)
    expected={(t,v,p) for t in range(1,25) for v in (1,8) for p in ('normal','mobile')}|{(25,v,'contexte') for v in (1,8)}
    if seen!=expected: raise ValueError('catalogue incomplete: 24 traitements (dont deux historiques), two voice counts and two profiles required')
    return rows

def markdown(text):
    blocks=[];paragraph=[];listing=[]
    def inline(s):
        s=html.escape(s)
        s=re.sub(r'`([^`]+)`',r'<code>\1</code>',s)
        return re.sub(r'\*\*([^*]+)\*\*',r'<strong>\1</strong>',s)
    def flush():
        if paragraph: blocks.append('<p>'+inline(' '.join(paragraph))+'</p>');paragraph.clear()
        if listing: blocks.append('<ul>'+''.join('<li>'+inline(s)+'</li>' for s in listing)+'</ul>');listing.clear()
    for line in text.splitlines():
        if not line.strip(): flush()
        elif line.startswith('#'):
            flush();level=len(line)-len(line.lstrip('#'));blocks.append(f'<h{level}>'+inline(line[level:].strip())+f'</h{level}>')
        elif line.startswith('- '):
            if paragraph: flush()
            listing.append(line[2:])
        else: paragraph.append(line.strip())
    flush();return '\n'.join(blocks)

def build(csv_path,output,metadata=None,fx_csv=None):
    root=Path(__file__).resolve().parents[1]
    rows=read_measurements(csv_path)
    catalogue=json.loads((root/'docs/module_catalog.json').read_text(encoding='utf-8'))
    if [m['type'] for m in catalogue]!=list(range(1,25)): raise ValueError('invalid documented catalogue')
    meta=json.loads(Path(metadata).read_text(encoding='utf-8-sig')) if metadata else {'cpu':platform.processor() or platform.machine(),'system':platform.platform(),'logical_cpus':'non precise'}
    reference=html.escape(f"CPU : {meta.get('cpu','non precise')} — {meta.get('logical_cpus','?')} processeurs logiques — {meta.get('system','?')}")
    cards=[]
    for m in catalogue:
        controls=' ; '.join(html.escape(c['label']) for c in m['controls'])
        cards.append(f"<article><h3>{m['type']}. {html.escape(m['name'])}</h3><p>{html.escape(m['description'])}</p><p class='small'>Facade : {controls}. Autres reglages par le bouton ….</p></article>")
    data=json.dumps(rows,ensure_ascii=False).replace('</','<\\/')
    body=markdown((root/'docs/MODE_EMPLOI.md').read_text(encoding='utf-8'))
    page='''<!doctype html><html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Modular 1.16.13 — Mode d'emploi et ressources</title>
<style>body{margin:0;background:#111114;color:#ded6c7;font:16px/1.6 system-ui,Arial,sans-serif}main{max-width:1060px;margin:auto;padding:28px}h1,h2,h3{line-height:1.25}h1{border-left:6px solid #e33d49;padding-left:16px}h2{margin-top:48px;color:#e8c66c}h3{margin-top:26px}a{color:#f18a94}code{background:#242229;padding:2px 6px}article{border:1px solid #44353a;padding:4px 18px;margin:12px 0}.small{font-size:13px;color:#b9b1a8}.chart{border:1px solid #67404a;padding:20px;margin-top:30px}select,button{background:#252127;color:#eee4d5;border:1px solid #85616a;padding:8px;font:inherit}.row{display:grid;grid-template-columns:235px 1fr 200px;gap:12px;align-items:center;margin:14px 0;font-size:13px}.track{height:13px;background:#302a30;position:relative}.bar{height:100%;background:#df555e}.p99{position:absolute;top:-3px;height:19px;width:2px;background:#efcd73}.new{color:#efcd73}#summary{padding:10px;border-left:3px solid #e33d49}nav a{margin-right:16px}.controls label{display:inline-block;margin:4px 20px 4px 0}table{border-collapse:collapse;width:100%;font-size:13px}th,td{text-align:left;padding:7px;border-bottom:1px solid #44353a}@media(max-width:750px){main{padding:16px}.row{grid-template-columns:1fr}.track{height:16px}}@media print{body{background:white;color:black}main{max-width:none;padding:0}h2,h3,.small{color:black}article,.chart{break-inside:avoid}.track{print-color-adjust:exact}.bar,.p99{print-color-adjust:exact}select{color:black;background:white}}
</style><main><nav><a href="#ressources">Graphique des ressources</a><a href="#catalogue">Les 24 traitements (dont deux historiques)</a></nav>'''+body+'''
<section class="chart" id="ressources"><h2>Ressources mesurees — classement des 24 traitements (dont deux historiques)</h2><p>REFERENCE</p><p class="small">48 kHz · 128 echantillons · traitements stereo · 0,5 s d'echauffement · 768 blocs mesures. Une instance par voix. Source de test preparee hors chronometrage. Configurations modernes V2 / Granulaire Live. Le profil mobile fait varier des parametres pendant la mesure.</p>
<div class="controls"><label>Voix <select id="voices"><option>1</option><option selected>8</option></select></label><label>Reglages <select id="profile"><option value="normal">Normaux</option><option value="mobile">Forts / parametres mobiles</option></select></label></div><p id="scale"></p><p class="small">Barre rouge : moyenne · trait jaune : P99. Le maximum ponctuel figure dans la colonne de droite. L'echelle s'adapte aux valeurs affichees.</p><div id="bars"></div><p id="summary"></p><h3>Suiveur avec un traitement cible</h3><p id="context"></p><p class="small">La ligne « suiveur seul » mesure son detection/lissage. Ce contexte additionnel inclut la source, le filtre pilote, le routage et les autres cases contournees. Le cout des mises a jour depend du parametre et du moteur cible.</p><noscript>Activer JavaScript pour le graphique interactif local ; toutes les valeurs sont aussi disponibles dans Diagnostics/performance-catalog.csv.</noscript></section>
<section id="catalogue"><h2>Catalogue des 24 traitements (dont deux historiques)</h2>CARDS</section>
<p class="small">Sources et licences : README.md, THIRD_PARTY_NOTICES.md et LICENSE dans le ZIP. Les courbes de ressources sont des mesures de reference, a confronter au compteur Audio sur votre machine.</p>
<script>const measurements=DATA;function fmt(n){return n.toFixed(2)+" %"}function show(){const v=+document.getElementById('voices').value,p=document.getElementById('profile').value;const rows=measurements.filter(x=>x.type<25&&x.voices===v&&x.profile===p).sort((a,b)=>a.mean_percent-b.mean_percent);const max=Math.max(...rows.map(x=>Math.max(x.mean_percent,x.p99_percent)));const scale=Math.max(5,Math.ceil(max/5)*5);document.getElementById('scale').textContent='Echelle : 0 a '+scale+' % du budget audio du bloc. '+v+' voix.';const box=document.getElementById('bars');box.replaceChildren();for(const r of rows){const row=document.createElement('div');row.className='row';const name=document.createElement('div');name.textContent=r.name+(r.type>=20?' · nouveau':'');if(r.type>=20)name.className='new';const track=document.createElement('div');track.className='track';const bar=document.createElement('div');bar.className='bar';bar.style.width=Math.min(100,r.mean_percent/scale*100)+'%';const peak=document.createElement('div');peak.className='p99';peak.style.left=Math.min(100,r.p99_percent/scale*100)+'%';track.append(bar,peak);const values=document.createElement('div');values.textContent=fmt(r.mean_percent)+' / P99 '+fmt(r.p99_percent)+' / max '+fmt(r.max_percent);row.append(name,track,values);box.append(row)}const context=measurements.find(x=>x.type===25&&x.voices===v);document.getElementById('context').textContent=context?'Suiveur + filtre + source : moyenne '+fmt(context.mean_percent)+', P99 '+fmt(context.p99_percent)+', maximum '+fmt(context.max_percent):'';document.getElementById('summary').textContent='Ces mesures representent un cout par traitement dans les conditions indiquees. Le compteur Audio de votre instrument permet de verifier le cout complet de votre chaine et ses pics.'}document.getElementById('voices').onchange=show;document.getElementById('profile').onchange=show;show();</script></main></html>'''
    if fx_csv:
        with Path(fx_csv).open(encoding='utf-8-sig',newline='') as f: effects=list(csv.DictReader(f))
        table='<section><h2>Effets Airwindows et contexte complet</h2><p>48 kHz, blocs de 128. Mesures reelles sur la meme machine. Les six boucles et les huit sources de modulation sont globales. La reverberation peut couter davantage que les petits filtres.</p><table><tr><th>Traitement</th><th>Voix</th><th>Moyenne</th><th>P99</th><th>Maximum</th></tr>'
        if len(effects)!=20: raise ValueError('incomplete FX measurements')
        for row in effects:
            vals=[float(row[k]) for k in ('mean_percent','p99_percent','max_percent')]
            if any(not math.isfinite(v) or v<0 for v in vals): raise ValueError('invalid FX timing')
            table+='<tr><td>'+html.escape(row['name'])+'</td><td>'+html.escape(row['voices'])+'</td>'+''.join('<td>'+format(v,'.2f')+' %</td>' for v in vals)+'</tr>'
        table+='</table></section>'
        page=page.replace('<section id="catalogue">',table+'<section id="catalogue">')
    page=page.replace('REFERENCE',reference).replace('CARDS','\n'.join(cards)).replace('DATA',data)
    Path(output).parent.mkdir(parents=True,exist_ok=True);Path(output).write_text(page,encoding='utf-8');return page

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--csv',required=True);parser.add_argument('--output',required=True);parser.add_argument('--metadata');parser.add_argument('--fx-csv');a=parser.parse_args();build(a.csv,a.output,a.metadata,a.fx_csv)
