# Coverage, set-size and strategy check written by OpenAI Codex (GPT-6). Unchanged below this line.
import itertools as it, pathlib, re, sys, time, collections, random
start=time.perf_counter()
root=pathlib.Path(sys.argv[1])
U=[''.join(p) for p in it.product('01234567',repeat=5)]
def score(g,s):
    left=list(s)
    b=0
    for i,c in enumerate(g):
        if c==left[i]:
            left[i]='-'
            b+=1
    w=0
    for i,c in enumerate(g):
        if c!=s[i] and c in left:
            left.remove(c)
            w+=1
    return str(b)+str(w)
def shape(g):
    return tuple(sorted(collections.Counter(g).values(),reverse=True))
first=collections.defaultdict(list)
lines=(root/'certificate6.txt').read_text('ascii').splitlines()
assert len(lines)==1719
for row in lines:
    assert re.fullmatch(r'[0-7]{5} [0-5] [0-5] [0-7]{5} [0-5] [0-5] [1-9]\d*',row)
    x,b,w,y,p,q,n=row.split()
    assert b+w!='50' and p+q!='50'
    first[x].append((b+w,y,p+q,int(n)))
shapes=collections.Counter(map(shape,U))
assert len(first)==len(shapes)==7 and set(map(shape,first))==set(shapes)
print("seeded sample",random.Random(5807).sample(range(1,1720),24))
for x,rows in first.items():
    a,={r[0] for r in rows}
    secrets=[s for s in U if score(x,s)==a]
    assert secrets
    print(x,shapes[shape(x)],a,len(secrets),len(rows),flush=True)
    # Construct every possible image of the second move, explicitly
    # extending forced renamings to all extra colours used by this move.
    moves=set()
    free=set("01234567")-set(x)
    maps=[]
    for pi in it.permutations(range(5)):
        relation=set(zip((x[j] for j in pi),x))
        if len(relation)==len(set(x)):
            maps.append((pi,dict(relation)))
    for _,y,t,n in rows:
        new=sorted(set(y)-set(x))
        orbit=set()
        for pi,forced in maps:
            for image in it.permutations(sorted(free),len(new)):
                d=forced | dict(zip(new,image))
                orbit.add(''.join(d[y[j]] for j in pi))
        assert y in orbit and moves.isdisjoint(orbit)
        moves.update(orbit)
        assert sum(score(y,s)==t for s in secrets)==n
    assert moves==set(U)
print("coverage and all sizes",time.perf_counter()-start,flush=True)
t=time.perf_counter()
tree={}
for raw in (root/'strategy7.txt').read_text('ascii').splitlines():
    prefix,g=raw.split(':')
    history=tuple(prefix.split())
    assert history not in tree and re.fullmatch('[0-7]{5}',g)
    tree[history]=g
seen=set()
def play(history,S):
    assert len(history)<7
    seen.add(history)
    buckets=collections.defaultdict(list)
    for s in S:buckets[score(tree[history],s)].append(s)
    for a,subset in buckets.items():
        if a=='50':
            assert subset==[tree[history]]
            hist[len(history)+1]+=1
        else:play(history+(a,),subset)
hist=collections.Counter()
play((),U)
print("strategy",hist,len(seen),len(tree),time.perf_counter()-t)
assert seen==set(tree) and sum(hist.values())==len(U)
