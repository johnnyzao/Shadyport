using ClayGraph.Common;
using ClayGraph.Runtime;
using ClayGraph.Rigging;

[ClayComponent("project.rigging.PostoStudyRigBehavior", DisplayName = "PostoStudyRigBehavior", Category = "Rigging")]
public sealed class PostoStudyRigBehavior : RigBehavior
{
    protected override void DefineRig(RigDefinition rig)
    {
        // Root Module: center_root
        rig.Module("Root", "center_root")
                .Side("Center")
                .Joint("Root", "Hips", bendAxis: "+X", twistAxis: "+Y")
                .FloatOption("SkeletonExtent", 179.627f);

        // Pelvis Module: pelvis_center_1
        rig.Module("Pelvis", "pelvis_center_1")
                .Side("Center")
                .Joint("Pelvis", "Hips", bendAxis: "+X", twistAxis: "+Y")
                .Parent("center_root");

        // FKSet Module: spine_center_1
        rig.Module("FKSet", "spine_center_1")
                .Side("Center")
                .Joint("Set", "Spine_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "Spine_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "Spine_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("pelvis_center_1", "Pelvis");

        // Leg Module: leg_right_1
        rig.Module("Leg", "leg_right_1")
                .Side("Right")
                .Joint("Chain", "RightUpLeg", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Chain", "RightLeg", bendAxis: "-X", twistAxis: "+Y")
                .Joint("Chain", "RightFoot", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Ball", "RightToeBase", bendAxis: "-X", twistAxis: "+Y")
                .StringOption("ForwardDirection", "+Z")
                .StringOption("Side", "Right")
                .FloatOption("footBackOffset", 12.7416f)
                .FloatOption("footFrontOffset", 12.7418f)
                .FloatOption("footFrontRadius", 4.58703f)
                .FloatOption("footLateralOffset", 4.58703f)
                .FloatOption("footMedialOffset", 4.58703f)
                .FloatOption("footMedialSign", 1f)
                .FloatOption("footRearRadius", 4.58703f)
                .Parent("pelvis_center_1", "Pelvis");

        // Leg Module: leg_left_1
        rig.Module("Leg", "leg_left_1")
                .Side("Left")
                .Joint("Chain", "LeftUpLeg", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Chain", "LeftLeg", bendAxis: "-X", twistAxis: "+Y")
                .Joint("Chain", "LeftFoot", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Ball", "LeftToeBase", bendAxis: "-X", twistAxis: "+Y")
                .StringOption("ForwardDirection", "+Z")
                .StringOption("Side", "Left")
                .FloatOption("footBackOffset", 12.7416f)
                .FloatOption("footFrontOffset", 12.7418f)
                .FloatOption("footFrontRadius", 4.58703f)
                .FloatOption("footLateralOffset", 4.58703f)
                .FloatOption("footMedialOffset", 4.58703f)
                .FloatOption("footMedialSign", -1f)
                .FloatOption("footRearRadius", 4.58703f)
                .Parent("pelvis_center_1", "Pelvis");

        // Head Module: head_center_1
        rig.Module("Head", "head_center_1")
                .Side("Center")
                .Joint("Head", "Head", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Neck", "Neck", bendAxis: "+X", twistAxis: "+Y")
                .Joint("AimOrigin", "Head", bendAxis: "+X", twistAxis: "+Y")
                .Parent("spine_center_1", "End1");

        // FKSet Module: clavicle_left_1
        rig.Module("FKSet", "clavicle_left_1")
                .Side("Left")
                .Joint("Set", "LeftShoulder", bendAxis: "-X", twistAxis: "+Y")
                .Parent("spine_center_1", "End1");

        // FKSet Module: clavicle_right_1
        rig.Module("FKSet", "clavicle_right_1")
                .Side("Right")
                .Joint("Set", "RightShoulder", bendAxis: "-X", twistAxis: "+Y")
                .Parent("spine_center_1", "End1");

        // Limb Module: arm_left_1
        rig.Module("Limb", "arm_left_1")
                .Side("Left")
                .Joint("Chain", "LeftArm", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Chain", "LeftForeArm", bendAxis: "+Z", twistAxis: "+Y")
                .Joint("Chain", "LeftHand", bendAxis: "+X", twistAxis: "+Y")
                .Parent("clavicle_left_1", "Start1");

        // Limb Module: arm_right_1
        rig.Module("Limb", "arm_right_1")
                .Side("Right")
                .Joint("Chain", "RightArm", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Chain", "RightForeArm", bendAxis: "-Z", twistAxis: "+Y")
                .Joint("Chain", "RightHand", bendAxis: "+X", twistAxis: "+Y")
                .Parent("clavicle_right_1", "Start1");

        // FKSet Module: index_finger_left_1_fk
        rig.Module("FKSet", "index_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "LeftHandIndex_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandIndex_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandIndex_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_left_1", "End");

        // FKSet Module: index_finger_right_1_fk
        rig.Module("FKSet", "index_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "RightHandIndex_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandIndex_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandIndex_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_right_1", "End");

        // FKSet Module: middle_finger_left_1_fk
        rig.Module("FKSet", "middle_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "LeftHandMiddle_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandMiddle_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandMiddle_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_left_1", "End");

        // FKSet Module: middle_finger_right_1_fk
        rig.Module("FKSet", "middle_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "RightHandMiddle_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandMiddle_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandMiddle_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_right_1", "End");

        // FKSet Module: thumb_finger_left_1_fk
        rig.Module("FKSet", "thumb_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "LeftHandThumb_01", bendAxis: "-Z", twistAxis: "+Y")
                .Joint("Set", "LeftHandThumb_02", bendAxis: "-Z", twistAxis: "+Y")
                .Joint("Set", "LeftHandThumb_03", bendAxis: "-Z", twistAxis: "+Y")
                .Parent("arm_left_1", "End");

        // FKSet Module: thumb_finger_right_1_fk
        rig.Module("FKSet", "thumb_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "RightHandThumb_01", bendAxis: "+Z", twistAxis: "+Y")
                .Joint("Set", "RightHandThumb_02", bendAxis: "+Z", twistAxis: "+Y")
                .Joint("Set", "RightHandThumb_03", bendAxis: "+Z", twistAxis: "+Y")
                .Parent("arm_right_1", "End");

        // FKSet Module: ring_finger_left_1_fk
        rig.Module("FKSet", "ring_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "LeftHandRing_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandRing_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandRing_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_left_1", "End");

        // FKSet Module: ring_finger_right_1_fk
        rig.Module("FKSet", "ring_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "RightHandRing_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandRing_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandRing_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_right_1", "End");

        // FKSet Module: little_finger_left_1_fk
        rig.Module("FKSet", "little_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "LeftHandPinky_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandPinky_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "LeftHandPinky_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_left_1", "End");

        // FKSet Module: little_finger_right_1_fk
        rig.Module("FKSet", "little_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "RightHandPinky_01", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandPinky_02", bendAxis: "+X", twistAxis: "+Y")
                .Joint("Set", "RightHandPinky_03", bendAxis: "+X", twistAxis: "+Y")
                .Parent("arm_right_1", "End");
    }
}
