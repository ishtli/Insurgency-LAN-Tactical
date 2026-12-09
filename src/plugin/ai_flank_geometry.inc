// Bounded local A* on walkable geometry, not a player tracker or navmesh patch.
#define AI_FLANK_NODES 289
#define AI_FLANK_POINTS 16
int AiFlankPlan(int bot,const float start[3],float bearing,float side,float depth,const float danger[3],float points[AI_FLANK_POINTS][3]){
    float angle=DegToRad(bearing);int gx=8+RoundToNearest((Cosine(angle)*depth+Sine(angle)*side)/96.0),gy=8+RoundToNearest((Sine(angle)*depth-Cosine(angle)*side)/96.0);
    if(gx<0||gx>16||gy<0||gy>16)return 0;int goal=gy*17+gx,origin=144;
    float cost[AI_FLANK_NODES];int parent[AI_FLANK_NODES];bool closed[AI_FLANK_NODES];float nodes[AI_FLANK_NODES][3];
    for(int i=0;i<AI_FLANK_NODES;i++){cost[i]=1000000000.0;parent[i]=-1;nodes[i][0]=start[0]+float(i%17-8)*96.0;nodes[i][1]=start[1]+float(i/17-8)*96.0;nodes[i][2]=start[2];}cost[origin]=0.0;
    bool found=false;
    for(int expanded=0;expanded<128;expanded++){
        int best=-1;float score=1000000000.0;
        for(int i=0;i<AI_FLANK_NODES;i++)if(!closed[i]&&cost[i]<1000000000.0){float dx=float(i%17-gx),dy=float(i/17-gy);float value=cost[i]+SquareRoot(dx*dx+dy*dy)*96.0;if(value<score){score=value;best=i;}}
        if(best<0)break;if(best==goal){found=true;break;}closed[best]=true;
        for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){
            if(x==0&&y==0)continue;int nx=best%17+x,ny=best/17+y;if(nx<0||nx>16||ny<0||ny>16)continue;int next=ny*17+nx;if(closed[next])continue;
            float step[3];step=nodes[next];step[2]=nodes[best][2];if(!AiFlankWalk(bot,nodes[best],step))continue;
            float dx=step[0]-danger[0],dy=step[1]-danger[1];float risk=SquareRoot(dx*dx+dy*dy);float penalty=risk<160.0?600.0*(1.0-risk/160.0):0.0;
            float candidate=cost[best]+(x!=0&&y!=0?135.7645:96.0)+penalty;
            if(candidate<cost[next]){cost[next]=candidate;parent[next]=best;nodes[next]=step;}
        }
    }
    if(!found)return 0;int reverse[AI_FLANK_POINTS],count=0,current=goal;
    while(current!=origin){if(current<0||count>=AI_FLANK_POINTS)return 0;reverse[count++]=current;current=parent[current];}
    for(int i=0;i<count;i++)points[i]=nodes[reverse[count-1-i]];return count;
}
