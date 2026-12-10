// Cover candidates use self + a frozen threat report and map callbacks only.
// Never seek a target entity or infer movement behind an obstruction.
float AiCoverRange(const float a[3],const float b[3]){float x=a[0]-b[0],y=a[1]-b[1];return SquareRoot(x*x+y*y);}
bool AiCoverRayNear(const float start[3],const float end[3],const float body[3],float radius){
    float length=0.0,along=0.0;for(int a=0;a<3;a++){float d=end[a]-start[a];length+=d*d;along+=(body[a]-start[a])*d;}
    if(length<1.0)return false;float fraction=along/length;if(fraction<0.0||fraction>1.0)return false;
    float distance=0.0;for(int a=0;a<3;a++){float offset=body[a]-(start[a]+(end[a]-start[a])*fraction);distance+=offset*offset;}return distance<=radius*radius;
}
int AiCoverGuardAction(float now,float holdUntil,float pressureUntil,float threatUntil){if(now>=threatUntil)return 0;if(now<holdUntil||now<pressureUntil)return 2;return 3;}
bool AiCoverPlan(int bot,const float start[3],const float threat[3],const float anchor[3],float radius,float goal[3],bool &duck){
    float dx=threat[0]-start[0],dy=threat[1]-start[1],length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;dx/=length;dy/=length;
    for(int ring=0;ring<3;ring++){
        float reach=ring==0?64.0:(ring==1?128.0:radius);if(reach>radius)reach=radius;
        for(int slot=0;slot<5;slot++){
            float side=(slot%2==0?1.0:-1.0)*(bot%2==0?1.0:-1.0),lateral=reach,back=0.0;
            if(slot>=2){lateral*=0.7071;back=reach*0.7071;}if(slot==4){lateral=0.0;back=reach;}
            float candidate[3];candidate=start;candidate[0]+=-dy*lateral*side-dx*back;candidate[1]+=dx*lateral*side-dy*back;
            if(AiCoverRange(candidate,anchor)>384.0||AiCoverReserved(bot,candidate))continue;
            // Ground projection can change the height at a curb or stair.
            // Judge protection at that final position, not at the old floor.
            bool crouch=false;if(!AiCoverWalk(bot,start,candidate)||!AiCoverBlocked(bot,candidate,threat,crouch))continue;
            goal=candidate;duck=crouch;return true;
        }
    }return false;
}
bool AiCoverEvade(int bot,const float start[3],const float threat[3],const float anchor[3],float goal[3]){
    float dx=threat[0]-start[0],dy=threat[1]-start[1],length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;dx/=length;dy/=length;
    for(int attempt=0;attempt<3;attempt++){
        float side=(attempt==0?1.0:-1.0)*(bot%2==0?1.0:-1.0);float candidate[3];candidate=start;
        if(attempt==2){candidate[0]-=dx*64.0;candidate[1]-=dy*64.0;}else{candidate[0]-=dy*side*72.0;candidate[1]+=dx*side*72.0;}
        if(AiCoverRange(candidate,anchor)<=384.0&&!AiCoverReserved(bot,candidate)&&AiCoverWalk(bot,start,candidate)){goal=candidate;return true;}
    }return false;
}
