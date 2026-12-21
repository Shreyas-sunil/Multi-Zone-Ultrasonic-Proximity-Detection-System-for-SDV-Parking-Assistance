import subprocess, json, re
items=json.load(open('index_items.json'))
n=int(re.search(r'Pages:\s+(\d+)',subprocess.run(['pdfinfo','out.pdf'],capture_output=True,text=True).stdout).group(1))
res={}
for pg in range(3,n+1):
    t=subprocess.run(['pdftotext','-f',str(pg),'-l',str(pg),'-layout','out.pdf','-'],capture_output=True,text=True).stdout
    lines=[re.sub(r'^o\s+','',l.strip()) for l in t.splitlines()]
    for it in items:
        if it in res: continue
        if it in lines: res[it]=pg
missing=[i for i in items if i not in res]
print(res); print("missing",missing)
json.dump(res,open('pages.json','w'))
