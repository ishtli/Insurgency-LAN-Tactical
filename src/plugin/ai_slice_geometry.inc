// Local geometric slice planner. AiSliceWall and AiSliceWalk are environment
// callbacks; neither accepts or queries an opponent. This core is executed with
// synthetic geometry by the offline checks, as well as compiled into SourcePawn.
#define AI_SLICE_STEPS 8
float AiSliceWrap(float angle){while(angle>180.0)angle-=360.0;while(angle< -180.0)angle+=360.0;return angle;}
int AiSliceStepCount(float tier){return RoundToCeil(48.0/(10.0-4.0*tier));}
bool AiSliceArcPoint(const float start[3],const float pivot[3],float sign,int step,float tier,float point[3]){
    float dx=start[0]-pivot[0],dy=start[1]-pivot[1];float radius=SquareRoot(dx*dx+dy*dy);
    if(radius<28.0||radius>=200.0)return false;
    float scale=radius<64.0?64.0/radius:1.0;dx*=scale;dy*=scale;
    float angle=DegToRad(sign*float(step)*(10.0-4.0*tier));
    point[0]=pivot[0]+dx*Cosine(angle)-dy*Sine(angle);point[1]=pivot[1]+dx*Sine(angle)+dy*Cosine(angle);point[2]=start[2];return true;
}
int AiSliceCandidate(int bot,const float start[3],const float eyes[3],float heading,float blocked,float clear,float tier,float pivot[3],float points[AI_SLICE_STEPS][3],float &sign){
    float hit[3];
    // Refine the visible silhouette edge. A plain wall that only leaves the
    // trace range produces a distant pivot and is rejected below.
    for(int i=0;i<8;i++){float middle=(blocked+clear)*0.5;if(AiSliceWall(bot,eyes,heading+middle,hit))blocked=middle;else clear=middle;}
    if(!AiSliceWall(bot,eyes,heading+blocked,pivot))return 0;
    sign=clear>blocked?-1.0:1.0;int count=AiSliceStepCount(tier);if(count>AI_SLICE_STEPS)return 0;
    float previous[3];for(int axis=0;axis<3;axis++)previous[axis]=start[axis];float length=0.0;
    for(int step=0;step<count;step++){
        if(!AiSliceArcPoint(start,pivot,sign,step+1,tier,points[step]))return 0;
        if(!AiSliceWalk(bot,previous,points[step]))return 0;
        float partX=points[step][0]-previous[0],partY=points[step][1]-previous[1];float part=SquareRoot(partX*partX+partY*partY);if(step==0&&part>56.0)return 0;
        length+=part;for(int axis=0;axis<3;axis++)previous[axis]=points[step][axis];
    }
    float dx=previous[0]-start[0],dy=previous[1]-start[1];float distance=SquareRoot(dx*dx+dy*dy);
    float forwardProgress=dx*Cosine(DegToRad(heading))+dy*Sine(DegToRad(heading));
    if(length>220.0||distance>180.0||forwardProgress< -48.0)return 0;return count;
}
int AiSlicePlan(int bot,const float start[3],const float eyes[3],float heading,float tier,float pivot[3],float points[AI_SLICE_STEPS][3],float &sign){
    float lastHit[3];bool last=AiSliceWall(bot,eyes,heading-60.0,lastHit);
    for(int sector=1;sector<=12;sector++){
        float angle=-60.0+float(sector)*10.0;float hit[3];bool blocked=AiSliceWall(bot,eyes,heading+angle,hit);
        if(last!=blocked){float a=last?angle-10.0:angle,b=last?angle:angle-10.0;int count=AiSliceCandidate(bot,start,eyes,heading,a,b,tier,pivot,points,sign);if(count>0)return count;}
        last=blocked;
    }
    return 0;
}
// Source usercmd forward/right axes, kept separate from the angle we pre-aim.
// Reprojecting world movement prevents turning the head from rotating the path.
void AiSliceWishWorld(float yaw,float forwardMove,float rightMove,float &x,float &y){
    float angle=DegToRad(yaw);x=Cosine(angle)*forwardMove+Sine(angle)*rightMove;y=Sine(angle)*forwardMove-Cosine(angle)*rightMove;
}
void AiSliceWishLocal(float yaw,float x,float y,float &forwardMove,float &rightMove){
    float angle=DegToRad(yaw);forwardMove=Cosine(angle)*x+Sine(angle)*y;rightMove=Sine(angle)*x-Cosine(angle)*y;
}
