// The grenade in one hand beside the shoulder and its overarm throw, laid over the stride of the empty hands.
// Component space: centimetres, X to the left, Y ahead, Z up. The right arm throws; ApplyMirror swaps the sides.
// The arm is written in joint angles, so the elbow and the hand draw arcs and the shoulder stays in its range.
namespace ShadyportThrowPose
{
    using FState=UShadyportBodyMesh::FThrowPose;

    // Degrees: lift from hanging, plane (0 out to the side, 90 ahead), axial turn (inwards positive) and elbow.
    struct FAngles
    {
        double Lift, Plane, Turn, Elbow;
        double& operator[](int32 I) { return I==0 ? Lift : I==1 ? Plane : I==2 ? Turn : Elbow; }
        double operator[](int32 I) const { return I==0 ? Lift : I==1 ? Plane : I==2 ? Turn : Elbow; }
    };
    constexpr FAngles Hold{58,13,-50,129}, Cocked{88,-7,-80,98}, Lag{97,3,-84,96}, Follow{86,68,-2,34},
        Across{50,84,30,44}, Belt{27,-16,24,62}, Weapon{28,50,-6,98};
    // The hand against the forearm for each of those arms.
    const FQuat HoldHand(.82440,-.07158,.09058,.55410), CockedHand(.76764,-.25728,.25746,.52750),
        AcrossHand(.54357,.13274,-.32014,.76448), BeltHand(.83924,-.26143,-.25596,.40226);

    // Where the closed palm keeps the grenade, in the HandGrip_R socket. The hands of the two bodies differ.
    const FTransform Palms[]={
        {FQuat(-.03090,-.04701,.74112,.66901),FVector(1.666,.623,2.134)},
        {FQuat(-.03584,-.06418,.72019,.68987),FVector(2.785,1.539,2.573)}};
    struct FFinger { const TCHAR* Bone; FQuat Closed[2]; };
    const FFinger Fingers[]={
        {TEXT("index_01_r"),{{-.0005,-.0287,-.1950,.9804},{-.0001,-.0258,-.3077,.9511}}},
        {TEXT("index_02_r"),{{.0016,.0077,-.2574,.9663},{.0025,.0074,-.3290,.9443}}},
        {TEXT("index_03_r"),{{-.0003,.0077,-.2366,.9716},{-.0001,.0077,-.2589,.9659}}},
        {TEXT("middle_01_r"),{{-.0004,.0260,-.0893,.9957},{-.0059,-.0056,-.1376,.9905}}},
        {TEXT("middle_02_r"),{{-.0012,-.0024,-.5352,.8447},{-.0015,-.0023,-.5888,.8083}}},
        {TEXT("middle_03_r"),{{-.0008,-.0027,-.3320,.9433},{-.0010,-.0026,-.3923,.9198}}},
        {TEXT("ring_01_r"),{{-.0048,.0286,-.2851,.9581},{-.0040,.0219,-.3324,.9429}}},
        {TEXT("ring_02_r"),{{-.0040,-.0144,-.2345,.9720},{-.0058,-.0138,-.4123,.9109}}},
        {TEXT("ring_03_r"),{{-.0003,-.0145,-.2185,.9757},{-.0009,-.0145,-.2616,.9651}}},
        {TEXT("pinky_01_r"),{{-.0919,.0794,-.2073,.9707},{-.0946,.0737,-.3438,.9314}}},
        {TEXT("pinky_02_r"),{{-.0061,-.0285,-.2387,.9706},{-.0116,-.0267,-.2245,.9740}}},
        {TEXT("pinky_03_r"),{{-.0012,-.0291,-.1620,.9864},{-.0048,-.0287,-.2487,.9682}}},
        {TEXT("thumb_01_r"),{{-.5240,.2953,.1374,.7870},{-.5582,.2644,.0714,.7832}}},
        {TEXT("thumb_02_r"),{{-.0325,-.0130,-.0684,.9970},{.0149,-.1301,-.1756,.9757}}},
        {TEXT("thumb_03_r"),{{.0015,-.0242,-.0520,.9984},{.0035,-.0397,-.0943,.9947}}}};

    // Each part of the back's share of the turn, and its upright rest, which lifts a crouched throw.
    struct FBack { const TCHAR* Bone; double Share; FQuat Upright; };
    const FBack Back[]={
        {TEXT("spine_01"),.14,{.00302,.03088,.17671,.98377}},
        {TEXT("spine_02"),.18,{-.00181,-.00862,-.01834,.99979}},
        {TEXT("spine_03"),.24,{-.00075,-.00594,-.02657,.99963}},
        {TEXT("spine_04"),.22,{.00018,-.00594,-.04421,.99900}},
        {TEXT("spine_05"),.22,{.00054,-.00195,.01071,.99994}}};

    // By speed: the grenade above the capsule's floor as it leaves, matching the aim line in ShadyportCaldera.cpp,
    // and how much of the stride's stoop the chest gives back to make room for the arm.
    struct FGait { double Speed, Ahead, Height, Rise; };
    constexpr FGait Upright[]={{0,51,160,.9},{205,54,154,1.2},{440,58,146,.2},{640,48,151,.95}};
    constexpr FGait Crouched[]={{0,47,128,.7},{215,50,130,.8}};
    template<int32 N> FGait At(const FGait (&Table)[N],double Speed)
    {
        int32 I=0;
        while (I<N-2 && Speed>Table[I+1].Speed) ++I;
        const double T=FMath::Clamp((Speed-Table[I].Speed)/(Table[I+1].Speed-Table[I].Speed),0.,1.);
        return {Speed,FMath::Lerp(Table[I].Ahead,Table[I+1].Ahead,T),FMath::Lerp(Table[I].Height,Table[I+1].Height,T),
            FMath::Lerp(Table[I].Rise,Table[I+1].Rise,T)};
    }

    // No speed and no acceleration at either end.
    double Ease(double A,double B,double X)
    {
        X=FMath::Clamp((X-A)/(B-A),0.,1.);
        return X*X*X*(X*(X*6.-15.)+10.);
    }
    // Smooth through every key without overshooting, at rest at both ends.
    struct FKey { double Time, Value; };
    template<int32 N> double Curve(const FKey (&K)[N],double T)
    {
        if (T<=K[0].Time) return K[0].Value;
        if (T>=K[N-1].Time) return K[N-1].Value;
        int32 I=0;
        while (T>K[I+1].Time) ++I;
        const auto Rate=[&](int32 J) { return (K[J+1].Value-K[J].Value)/(K[J+1].Time-K[J].Time); };
        const auto Slope=[&](int32 J)
        {
            if (J<=0 || J>=N-1) return 0.;
            const double A=Rate(J-1), B=Rate(J);
            if (A*B<=0.) return 0.;
            const double H=K[J].Time-K[J-1].Time, G=K[J+1].Time-K[J].Time;
            return 3.*(H+G)/((2.*G+H)/A+(G+2.*H)/B);
        };
        const double H=K[I+1].Time-K[I].Time, U=(T-K[I].Time)/H, U2=U*U, U3=U2*U;
        return (2.*U3-3.*U2+1.)*K[I].Value+(U3-2.*U2+U)*H*Slope(I)+(3.*U2-2.*U3)*K[I+1].Value+(U3-U2)*H*Slope(I+1);
    }
    FQuat Turned(const FVector& Axis,double Degrees) { return FQuat(Axis,FMath::DegreesToRadians(Degrees)); }

    struct FArm
    {
        int32 Collar, Upper, Lower, Hand, UpperTwist[2], LowerTwist[2];
        double Side, UpperLength, LowerLength;
        FQuat HandBind;
        // Solved: joints, and rotations of the three bones.
        FVector Root, Elbow, Wrist;
        FQuat UpperQ, LowerQ, HandQ;
        double Roll=0.;

        bool Read(TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref,bool bRight)
        {
            const auto Find=[&](const TCHAR* Left,const TCHAR* Right) { return Ref.FindBoneIndex(bRight ? Right : Left); };
            Collar=Find(TEXT("clavicle_l"),TEXT("clavicle_r"));
            Upper=Find(TEXT("upperarm_l"),TEXT("upperarm_r"));
            Lower=Find(TEXT("lowerarm_l"),TEXT("lowerarm_r"));
            Hand=Find(TEXT("hand_l"),TEXT("hand_r"));
            UpperTwist[0]=Find(TEXT("upperarm_twist_01_l"),TEXT("upperarm_twist_01_r"));
            UpperTwist[1]=Find(TEXT("upperarm_twist_02_l"),TEXT("upperarm_twist_02_r"));
            LowerTwist[0]=Find(TEXT("lowerarm_twist_01_l"),TEXT("lowerarm_twist_01_r"));
            LowerTwist[1]=Find(TEXT("lowerarm_twist_02_l"),TEXT("lowerarm_twist_02_r"));
            Side=bRight ? -1. : 1.;
            if (Collar<0 || Upper<0 || Lower<0 || Hand<0) return false;
            HandBind=Ref.GetRefBonePose()[Hand].GetRotation();
            Load(Pose);
            UpperLength=(Elbow-Root).Size();
            LowerLength=(Wrist-Elbow).Size();
            return UpperLength>1. && LowerLength>1.;
        }
        void Load(TArrayView<const FTransform> Pose)
        {
            Root=Pose[Upper].GetLocation(); Elbow=Pose[Lower].GetLocation(); Wrist=Pose[Hand].GetLocation();
            UpperQ=Pose[Upper].GetRotation(); LowerQ=Pose[Lower].GetRotation(); HandQ=Pose[Hand].GetRotation();
        }
        // The elbow is a hinge about the bones' own Z axis.
        void Aim(const FVector& Along,const FVector& Down)
        {
            Elbow=Root+Along*UpperLength;
            Wrist=Elbow+Down*LowerLength;
            FVector Hinge=FVector::CrossProduct(Along,Down);
            Hinge=Hinge.Size()<1.e-4 ? LowerQ.GetAxisZ() : Hinge.GetSafeNormal();
            UpperQ=FRotationMatrix::MakeFromXZ(Along*Side,Hinge).ToQuat();
            LowerQ=FRotationMatrix::MakeFromXZ(Down*Side,Hinge).ToQuat();
        }
        void Set(const FQuat& Chest,const FAngles& K)
        {
            const double E=FMath::DegreesToRadians(K.Lift), P=FMath::DegreesToRadians(K.Plane);
            const double A=FMath::DegreesToRadians(K.Turn), F=FMath::DegreesToRadians(K.Elbow);
            const FVector U(Side*FMath::Sin(E)*FMath::Cos(P),FMath::Sin(E)*FMath::Sin(P),-FMath::Cos(E));
            const FVector Front=FQuat::FindBetweenNormals(-FVector::UpVector,U).RotateVector(FVector::RightVector);
            const FVector Bend=Front*FMath::Cos(A)+FVector::CrossProduct(U,Front)*FMath::Sin(A);
            Aim(Chest.RotateVector(U),Chest.RotateVector(U*FMath::Cos(F)+Bend*FMath::Sin(F)));
        }
        FAngles Get(const FQuat& Chest) const
        {
            const FVector U=Chest.UnrotateVector((Elbow-Root).GetSafeNormal()), V=Chest.UnrotateVector((Wrist-Elbow).GetSafeNormal());
            const FVector Front=FQuat::FindBetweenNormals(-FVector::UpVector,U).RotateVector(FVector::RightVector);
            const FVector Bend=(V-U*(U|V)).GetSafeNormal();
            return {FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(-U.Z,-1.,1.))),FMath::RadiansToDegrees(FMath::Atan2(U.Y,Side*U.X)),
                FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Front,Bend)|U,Front|Bend)),
                FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(U|V,-1.,1.)))};
        }
        void Reach(const FVector& Goal,const FVector& Pole)
        {
            const double A=UpperLength, B=LowerLength;
            const FVector Line=Goal-Root, Axis=Line.GetSafeNormal();
            const double D=FMath::Clamp(Line.Size(),FMath::Sqrt(A*A+B*B+2.*A*B*FMath::Cos(FMath::DegreesToRadians(141.))),(A+B)*.995);
            const double Along=(A*A-B*B+D*D)/(2.*D);
            const FVector Point=Axis*Along+(Pole-Axis*(Pole|Axis)).GetSafeNormal()*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
            Aim(Point.GetSafeNormal(),(Axis*D-Point).GetSafeNormal());
        }
        // The wrist inside its range: the turn about the forearm, then the bend.
        void Grip(const FQuat& Wanted)
        {
            FQuat Local=LowerQ.Inverse()*Wanted;
            if (Local.W<0.) Local=FQuat(-Local.X,-Local.Y,-Local.Z,-Local.W);
            const double Length=FMath::Max(1.e-6,FMath::Sqrt(Local.X*Local.X+Local.W*Local.W));
            const FQuat Twist(Local.X/Length,0.,0.,Local.W/Length);
            FQuat Bend=Local*Twist.Inverse();
            const double Rest=FMath::RadiansToDegrees(2.*FMath::Atan2(HandBind.X,HandBind.W));
            Roll=FMath::Clamp(FRotator::NormalizeAxis(FMath::RadiansToDegrees(2.*FMath::Atan2(Twist.X,Twist.W))-Rest),-90.,90.);
            const double Angle=FMath::RadiansToDegrees(2.*FMath::Acos(FMath::Clamp(FMath::Abs(Bend.W),0.,1.)));
            if (Angle>58.) Bend=FQuat::Slerp(FQuat::Identity,Bend,58./Angle);
            HandQ=(LowerQ*Bend*Turned(FVector::ForwardVector,Rest+Roll)).GetNormalized();
        }
        FQuat Local() const { return LowerQ.Inverse()*HandQ; }
        void Write(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref) const
        {
            const auto Put=[&](int32 Bone,const FQuat& Q,const FVector& P)
            {
                TransformBranch(Pose,Ref,Bone,(Q*Pose[Bone].GetRotation().Inverse()).GetNormalized(),P);
            };
            Put(Upper,UpperQ,Root);
            Put(Lower,LowerQ,Elbow);
            Put(Hand,HandQ,Wrist);
            // The skin of the forearm turns with the hand, a share at a time.
            static constexpr double Share[]={.72,.34};
            for (int32 I=0;I<2;++I)
                if (const int32 Bone=LowerTwist[I]; Bone>=0)
                    Pose[Bone].SetRotation((LowerQ*Turned(FVector::ForwardVector,Roll*Share[I])*Ref.GetRefBonePose()[Bone].GetRotation()).GetNormalized());
        }
        // The shoulder's axial turn runs down the arm instead of wringing the deltoid.
        void ShareTurn(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref) const
        {
            const FQuat Bind=Ref.GetRefBonePose()[Upper].GetRotation();
            const FQuat Local=Pose[Collar].GetRotation().Inverse()*Pose[Upper].GetRotation()*Bind.Inverse();
            const FVector Bone=Bind.GetAxisX();
            const double Sign=Local.W<0. ? -1. : 1.;
            const double Angle=2.*FMath::Atan2(Sign*(FVector(Local.X,Local.Y,Local.Z)|Bone),Sign*Local.W);
            const FVector Axis=Pose[Upper].GetRotation().GetAxisX();
            const int32 Parts[]={Upper,UpperTwist[0],UpperTwist[1]};
            static constexpr double Share[]={.5,.7,.88};
            for (int32 I=0;I<3;++I)
                if (Parts[I]>=0)
                    Pose[Parts[I]].SetRotation((FQuat(Axis,-Angle*(1.-Share[I]))*Pose[Parts[I]].GetRotation()).GetNormalized());
        }
    };

    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FState& State,double Speed,double Low,double Weight,const FTransform& Socket)
    {
        FArm Arm, Free;
        if (Pose.Num()!=Ref.GetNum() || !Arm.Read(Pose,Ref,true) || !Free.Read(Pose,Ref,false)) return;
        const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05")), Head=Ref.FindBoneIndex(TEXT("head"));
        if (Chest<0 || Head<0) return;
        const auto Turn=[&](int32 Bone,const FQuat& Q) { TransformBranch(Pose,Ref,Bone,Q,Pose[Bone].GetLocation()); };

        constexpr double R=FState::Release, End=FState::End;
        const bool bThrown=State.Time>=0.;
        const double T=State.Time, Age=T-R;
        // Torso first, then the shoulder, the elbow and the hand.
        const double Wind=Ease(0.,.86,State.Pull), Raise=Ease(.04,.94,State.Pull), Roll=Ease(.1,1.,State.Pull), Bend=Ease(0.,.9,State.Pull);
        const double Yaw=!bThrown ? 24.*Wind : Curve({{0.,24.*Wind},{.09,2.},{R,-13.},{.25,-24.},{.42,-15.},{End-.06,0.}},T);
        const double Lean=!bThrown ? 6.*Wind : Curve({{0.,6.*Wind},{R,-8.},{.26,-15.},{.45,-7.},{End-.06,0.}},T);
        const double Tilt=!bThrown ? -3.*Wind : Curve({{0.,-3.*Wind},{R-.02,8.},{.3,4.},{.5,0.}},T);
        const double Effort=!bThrown ? Wind : Curve({{0.,Wind},{R+.06,1.},{End-.1,0.}},T);
        const FGait Stand=At(Upright,Speed), Stoop=At(Crouched,Speed);

        // The arm as the layers below left it. Every local rotation survives the turns of its parents.
        TArray<TPair<int32,FTransform>,TInlineAllocator<48>> Under;
        for (int32 I=Arm.Upper;I<Pose.Num();++I)
            if (I==Arm.Upper || Ref.BoneIsChildOf(I,Arm.Upper)) Under.Emplace(I,Pose[I].GetRelativeTransform(Pose[Ref.GetParentIndex(I)]));

        int32 Spine[UE_ARRAY_COUNT(Back)];
        for (int32 I=0;I<UE_ARRAY_COUNT(Back);++I)
            if ((Spine[I]=Ref.FindBoneIndex(Back[I].Bone))<0) return;
        if (Low*Effort>0.)
            for (int32 I=0;I<UE_ARRAY_COUNT(Back);++I)
            {
                const FQuat Parent=Pose[Ref.GetParentIndex(Spine[I])].GetRotation(), Now=Pose[Spine[I]].GetRotation();
                Turn(Spine[I],Parent*FQuat::Slerp(Parent.Inverse()*Now,Back[I].Upright,Low*Effort*.6)*Now.Inverse());
            }
        const FQuat ChestBind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Chest).GetRotation().Inverse();
        const FQuat Look=Pose[Head].GetRotation();
        const FVector Rise=(Pose[Chest].GetRotation()*ChestBind).GetAxisZ();
        const double Up=Effort*FMath::Max(0.,FMath::RadiansToDegrees(FMath::Atan2(Rise.Y,Rise.Z))-4.)*FMath::Lerp(Stand.Rise,Stoop.Rise,Low);
        for (int32 I=0;I<UE_ARRAY_COUNT(Back);++I)
            Turn(Spine[I],Turned(FVector::UpVector,Yaw*Back[I].Share)*Turned(FVector::ForwardVector,(Lean+Up)*Back[I].Share)*
                Turned(FVector::RightVector,(Tilt+5.*Effort*Low)*Back[I].Share));
        // The eyes stay on the target.
        static const TPair<const TCHAR*,double> Nape[]={{TEXT("neck_01"),.3},{TEXT("neck_02"),.5},{TEXT("head"),.92}};
        for (const auto& [Name,Share] : Nape)
            if (const int32 Bone=Ref.FindBoneIndex(Name); Bone>=0)
                Turn(Bone,FQuat::Slerp(FQuat::Identity,Look*Pose[Head].GetRotation().Inverse(),Share));

        const FQuat Frame=FQuat::Slerp(FQuat::Identity,(Pose[Chest].GetRotation()*ChestBind).GetNormalized(),.75);
        Arm.Load(Pose);
        const FAngles Gait=Arm.Get(Frame);
        // Hold, with a trace of the stride, and what is drawn from the belt or wound up on top of it.
        const double Sway=.05*(1.+FMath::Clamp(Speed/150.,0.,1.));
        FAngles Ready=Hold;
        Ready.Lift+=FMath::Clamp(Gait.Lift-20.,-40.,40.)*Sway;
        Ready.Plane+=FMath::Clamp(Gait.Plane-20.,-40.,40.)*Sway;
        Ready.Elbow+=FMath::Clamp(Gait.Elbow-45.,-40.,40.)*Sway;
        if (State.Draw<1. && !bThrown)
            for (int32 I=0;I<4;++I) Ready[I]=Curve({{0.,Weapon[I]},{.42,Belt[I]},{1.,Ready[I]}},State.Draw);
        const double Joined[]={Raise,Raise,Roll,Bend};
        FAngles K;
        for (int32 I=0;I<4;++I) K[I]=Ready[I]+(Cocked[I]-Ready[I])*Joined[I];
        const FQuat Wound=FQuat::Slerp(FQuat::Slerp(BeltHand,HoldHand,bThrown ? 1. : Ease(.42,1.,State.Draw)),CockedHand,Roll);

        // The collar gives a third of the arm's lift past 30 degrees, back in the wind-up and forward as it leaves.
        const double Lift=!bThrown ? K.Lift : Curve({{0.,K.Lift},{.05,Lag.Lift},{R,106.},{.24,Follow.Lift},{.34,Across.Lift},{.51,Belt.Lift},{End,Weapon.Lift}},T);
        const double Ahead=!bThrown ? -9.*Raise : Curve({{0.,-9.*Raise},{R,11.},{.25,14.},{.5,0.}},T);
        Turn(Arm.Collar,Turned(FVector::UpVector,-Ahead)*Turned(FVector::RightVector,.3*FMath::Max(0.,Lift-30.)));
        Arm.Load(Pose);

        FQuat Hand=Wound;
        if (bThrown)
        {
            // The release is solved so the grenade leaves exactly where the aim line starts.
            static const FQuat Palm=[]()
            {
                const FVector Fingertips=FVector(.02,.72,.69).GetSafeNormal(), Inside(.12,.69,-.72);
                return FRotationMatrix::MakeFromXY(-Fingertips,Inside).ToQuat();
            }();
            const FVector Held=(Palms[State.bHush ? 1 : 0]*Socket).GetLocation();
            const FVector Point(-17.5,FMath::Lerp(Stand.Ahead,Stoop.Ahead,Low),FMath::Lerp(Stand.Height,Stoop.Height,Low));
            Arm.Reach(Point-Palm.RotateVector(Held),Frame.RotateVector(FVector(-.95,.25,-.1)));
            Arm.Grip(Palm);
            FAngles Leave=Arm.Get(Frame);
            Leave.Turn=FRotator::NormalizeAxis(Leave.Turn+40.)-40.;
            const FQuat LeaveHand=Arm.Local();
            const FAngles Start=K;
            for (int32 I=0;I<4;++I)
                K[I]=Curve({{0.,Start[I]},{.05,Lag[I]},{R,Leave[I]},{.24,Follow[I]},{.34,Across[I]},{.51,Belt[I]},{End,Weapon[I]}},T);
            Hand=FQuat::Slerp(FQuat::Slerp(FQuat::Slerp(Wound,LeaveHand,Ease(.03,R,T)),AcrossHand,Ease(R,.34,T)),BeltHand,Ease(.3,.51,T));
        }
        Arm.Set(Frame,K);
        Arm.Grip(Arm.LowerQ*Hand);
        Arm.Write(Pose,Ref);

        // The free arm lifts a little as a counterweight and falls back into the stride.
        const double Lead=!bThrown ? Ease(.05,1.,State.Pull) : Curve({{0.,Ease(.05,1.,State.Pull)},{R,.42},{.42,0.}},T);
        if (Lead>0.)
        {
            Free.Load(Pose);
            const FQuat Own=Free.Local();
            const FQuat Before[]={Free.UpperQ,Free.LowerQ,Free.HandQ};
            FAngles L=Free.Get(Frame);
            L.Lift+=(42.-L.Lift)*Lead*.8;
            L.Plane+=(56.-L.Plane)*Lead*.8;
            L.Elbow+=(50.-L.Elbow)*Lead*.8;
            Free.Set(Frame,L);
            Free.Grip(Free.LowerQ*Own);
            // The clip's own bone rolls leave with the first moments of the lift.
            const double In=Ease(0.,.2,Lead);
            const FQuat After[]={Free.UpperQ,Free.LowerQ,Free.HandQ};
            const int32 Parts[]={Free.Upper,Free.Lower,Free.Hand};
            FTransform Locals[3];
            for (int32 I=0;I<3;++I) Locals[I]=Pose[Parts[I]].GetRelativeTransform(Pose[Ref.GetParentIndex(Parts[I])]);
            const FQuat Collar=Pose[Free.Collar].GetRotation();
            const FQuat Goal[]={Collar.Inverse()*After[0],After[0].Inverse()*After[1],After[1].Inverse()*After[2]};
            for (int32 I=0;I<3;++I)
            {
                const int32 Parent=Ref.GetParentIndex(Parts[I]);
                const FQuat Q=Pose[Parent].GetRotation()*FQuat::Slerp(Locals[I].GetRotation(),Goal[I],In);
                Turn(Parts[I],(Q*Pose[Parts[I]].GetRotation().Inverse()).GetNormalized());
            }
        }
        Arm.ShareTurn(Pose,Ref);

        // From and back to the weapon's own hold, and the fingers: closed on the grenade, open as it leaves.
        const double Mix=Weight*(bThrown ? 1.-Ease(.51,End,T) : FMath::Max(Raise,Ease(0.,.42,State.Draw)));
        const double Fist=Weight*(bThrown ? 1.-Ease(R+.16,R+.36,T) : FMath::Max(Raise,Ease(.3,.62,State.Draw)));
        const double Open=bThrown ? Ease(0.,.07,Age) : 0.;
        TArray<FQuat,TInlineAllocator<48>> Locals;
        for (const auto& [Bone,Local] : Under)
            Locals.Add(Pose[Ref.GetParentIndex(Bone)].GetRotation().Inverse()*Pose[Bone].GetRotation());
        for (int32 I=0;I<Under.Num();++I)
        {
            const int32 Bone=Under[I].Key;
            FTransform Local=Under[I].Value;
            if (Ref.BoneIsChildOf(Bone,Arm.Hand))
            {
                FQuat Goal=Ref.GetRefBonePose()[Bone].GetRotation();
                const FName Name=Ref.GetBoneName(Bone);
                for (const auto& Finger : Fingers)
                    if (Name==FName(Finger.Bone)) { Goal=FQuat::Slerp(Finger.Closed[State.bHush ? 1 : 0],Goal,Open); break; }
                Local.SetRotation(FQuat::Slerp(Local.GetRotation(),Goal,Fist).GetNormalized());
            }
            else Local.SetRotation(FQuat::Slerp(Local.GetRotation(),Locals[I],Mix).GetNormalized());
            Pose[Bone]=Local*Pose[Ref.GetParentIndex(Bone)];
        }
    }
}

FTransform UShadyportBodyMesh::FThrowPose::Grip() const
{
    FTransform Out=ShadyportThrowPose::Palms[bHush ? 1 : 0];
    // The palm was fitted on Tremor. This brings the middle of the others to the same place.
    static const FVector Centre[]={{-.8304,-3.1515,-.2284},{0,0,0},{.0875,-1.5441,-1.6459},{0,0,0},{0,0,0},{-.6613,-2.8087,-.2023}};
    if (Shown && Shown<=UE_ARRAY_COUNT(Centre)) Out.AddToTranslation(Out.GetRotation().RotateVector(Centre[Shown-1]));
    return Out;
}

bool UShadyportBodyMesh::FThrowPose::Tick(uint8 Utility,double Swing,double InPull,bool bCut,double Dt)
{
    const bool bWasActive=Active();
    if (bCut || (!Utility && Swing<0. && !bWasActive))
    {
        Draw=Pull=0.;
        Time=-1.;
        Shown=0;
        bSwap=false;
        return bWasActive;
    }
    bool bJump=false;
    if (Swing>=0.)
    {
        // A late release is caught up at three times the pace instead of in one frame.
        Time=Time<0. && !bWasActive ? Swing : FMath::Max(FMath::Max(Time,0.),FMath::Min(Swing,FMath::Max(Time,0.)+3.*Dt));
        if (Utility) return false;
        Shown=0;
        Draw=0.;
        return false;
    }
    if (Time>=0.)
    {
        // Another grenade during the return, or a wind-up that ended without a throw.
        bJump=Time<End-.05;
        if (!Utility || Time>Release) { Draw=0.; Shown=0; }
        Time=-1.;
    }
    Pull=InPull;
    const double Step=Dt/DrawSeconds;
    if (Shown==Utility) Draw=FMath::Clamp(Draw+(Utility ? bSwap ? 1.12*Step : Step : -Step),0.,1.);
    else if (!Shown)
    {
        Draw=FMath::Min(1.,Draw+Step);
        if (Draw>=Fetch) Shown=Utility;
    }
    else
    {
        // Back to the belt: to put it away or to change it for another.
        bSwap=Utility!=0;
        Draw-=bSwap ? 1.12*Step : Step;
        if (Draw<=Fetch) Shown=Utility;
    }
    if (Draw<=0. || Draw>=1.) bSwap=false;
    return bJump;
}
