B="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
def enc(vals):
    out=[];last=None;d=0
    for v in vals:
        v=int(round(v)); v=v+4096 if v<0 else v; s=B[(v>>6)&63]+B[v&63]
        if s==last: d+=1
        else:
            if d: out.append(f"#{d}#"); d=0
            out.append(s)
        last=s
    if d: out.append(f"#{d}#")
    return "".join(out)
