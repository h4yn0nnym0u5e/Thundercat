# Experimental code to convert CSV scene to JSON
# Though it might be more compact, but turns out to
# be bigger unless squashed into unreadability

import fileinput 
from os import path
import json

fn = "scene-0"
fp = "../settings/MRAM image/s"

ffp = path.join(fp,fn+".csv")
# print(ffp)

d = {}

def addToDict(dct, pth,val):
    if len(val) > 0:
        key = pth[0]
        if key not in dct:
            dct[key] = {}
        if len(pth) > 1:
            addToDict(dct[key], pth[1:], val)
        else:
            if len(val) == 1:
                v = val[0]
                if 0: # save numbers as integers rather than strings
                    try:
                        v = int(v)
                    except:
                        try:
                            v = int(v,16)
                        except:
                            pass                    
                dct[key] = v
            else:
                dct[key] = ','.join(val)                

fi = fileinput.input(ffp)
for li in fi:
    li = li.strip() # remove trailing newline
    pth = li.split('.') # split to config item path
    val = pth[-1].split(',') # item value(s) are in last element
    pth[-1] = val[0] # put leaf name back into path...
    del val[0] # ...and remove from value
    val = list(map(lambda x : x.strip(), val)) # remove whitespace at ends of value
    val = list(map(lambda x : x.strip('"'), val)) # remove quotes at ends of value
    #print(pth, val)
    addToDict(d, pth, val)

j = json.dumps(d, indent=2, separators=(',',':'))
#j = json.dumps(d, separators=(',',':'))
print(j)
