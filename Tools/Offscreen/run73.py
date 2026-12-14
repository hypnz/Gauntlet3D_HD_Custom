from phase73 import render
import sys
a,w,d,n,s=sys.argv[1:]
render(a,int(w),int(d),int(n),'Scenes/'+s+'.json')
