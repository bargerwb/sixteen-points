"""Continuous crayon paths. Coordinates are paper millimetres."""
import numpy as np, math
strokes=[]
def line(start,end,kind,*xy):
    p=np.array(xy,dtype=float).reshape(-1,2)
    p[:,1]-=31
    d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
    a=np.linspace(0,d[-1],int(d[-1]*2)+2)
    u=a/d[-1]
    times=start+(end-start)*(.78*u+.22*np.arccos(1-2*u)/math.pi)
    path=np.stack([np.interp(a,d,v) for v in p.T],axis=1)
    for i in range(2):
        path[:,i]+=(.33*np.sin(a*.59+start+i*2)+.16*np.cos(a*1.71+i*3)+.06*np.sin(a*3.6+i))*np.sin(math.pi*u)**.25
    strokes.append((times,path,kind))
line(0,.82,0,-25,49,-19,55,1,52,22,54,30,49,32,42,25,34,12,35,-9,30,-23,31,-27,39,-25,50)
line(.89,1.72,0,-22,36,-19,23,-23,1,-26,0,-21,1,-17,22,-14,35,-12,19,-14,2,-18,1)
line(1.84,2.51,0,14,38,23,19,14,0,10,1,16,0,25,19,21,39,31,19,26,1,21,0)
line(2.59,3.32,0,29,50,35,38,29,41,23,38,21,46,12,35,16,49,5,34,6,48,-7,35,-4,49,-17,35,-13,50,-22,38,-17,54)
line(3.34,4.04,0,-13,52,-28,69,-38,71,-50,60,-49,56,-34,57,-24,34,-30,53,-34,61,-27,63,-26,49,-23,56,-19,51)
line(4.10,4.29,0,-48,61,-46,57,-51,58,-49,61,-48,57)
line(4.39,4.56,0,-39,66,-37,67,-37,65,-39,65,-38,67,-38,65)
line(4.64,4.88,1,-32,68,-29,73,-21,76,-25,69,-32,68)
line(4.93,5.55,0,-35,70,-40,86,-48,92,-41,86,-43,99,-42,94,-53,100,-42,93,-36,102)
line(5.61,6.29,0,-34,70,-28,83,-30,96,-28,85,-17,97,-18,105,-17,97,-9,108,-16,96,-7,99)
line(6.85,7.79,2,46,-2,55,7,56,33,52,53,39,65,32,80,38,66,24,68)
line(7.84,8.54,2,40,65,58,55,62,40,63,8,76,-3,60,1,58,32)
line(8.60,9.13,2,59,41,75,60,88,63,78,61,83,78)
line(10.25,11.12,2,79,63,69,51,61,48,58,63,65,74,74,80)
line(11.17,12.35,2,65,74,64,88,57,95,64,88,73,96)
line(12.44,13.45,2,60,64,52,80,48,89,37,95,48,89,49,100)
def grip(t):
    prev=strokes[0][1][0]; last=0
    for times,path,k in strokes+[(np.array([14.45]),np.array([[87.,-12.]]),2)]:
        if t<times[0]:
            a=np.clip((t-last)/(times[0]-last),0,1)
            return [*(prev+(path[0]-prev)*a*a*(3-2*a)),0, (2.3+min(8,np.linalg.norm(path[0]-prev)*.2))*math.sin(math.pi*a)+3*a*(last>13)]
        if t<=times[-1]:
            return [*[np.interp(t,times,v) for v in path.T],max(.03,min(1,(t-times[0])*51+.03,(times[-1]-t)*51+.03))*(.78+.13*math.sin(t*26)+.07*math.sin(t*50)),0]
        prev=path[-1];last=times[-1]
    return [87.,-12.,0,3.]
if __name__=='__main__':
    a=np.array([[i/96,*grip(i/96)] for i in range(2305)])
    np.savetxt('contact.csv',a[:,:4],delimiter=',',header='t,x,y,pressure',comments='',fmt='%.6f')
    np.savetxt('grip.dat',a,fmt='%.6f')
    with open('path.dat','w') as f:
        for i,(ts,p,k) in enumerate(strokes):
            for t,(x,y) in zip(ts,p): print(i,k,t,x,y,file=f)
