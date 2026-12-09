// Pure launch calculation, also executed by the offline trajectory checks.
bool AiSolveThrow(float flat,float height,float speed,float gravity,bool high,float &elevation,float &flight){
    if(flat<1.0||speed<1.0||gravity<1.0)return false;
    float square=speed*speed,disc=square*square-gravity*(gravity*flat*flat+2.0*height*square);if(disc<0.0)return false;
    float root=SquareRoot(disc);
    elevation=ArcTangent((square+(high?root:-root))/(gravity*flat));if(elevation>1.05||elevation< -0.52)return false;
    flight=flat/(speed*Cosine(elevation));return flight>0.0&&flight<=2.5;
}
