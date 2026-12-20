using ClayGraph.Common;
using ClayGraph.Runtime;
using ClayGraph.Rigging;

[ClayComponent("project.rigging.LadraoSacudirRigBehavior", DisplayName = "LadraoSacudirRigBehavior", Category = "Rigging")]
public sealed class LadraoSacudirRigBehavior : RigBehavior
{
    protected override void DefineRig(RigDefinition rig)
    {
        // Root Module: center_root
        rig.Module("Root", "center_root")
                .Side("Center")
                .Joint("Root", "pelvis", bendAxis: "-Z", twistAxis: "+X")
                .FloatOption("SkeletonExtent", 161.824f);

        // Pelvis Module: pelvis_center_1
        rig.Module("Pelvis", "pelvis_center_1")
                .Side("Center")
                .Joint("Pelvis", "pelvis", bendAxis: "-Z", twistAxis: "+X")
                .Parent("center_root");

        // FKSet Module: spine_center_1
        rig.Module("FKSet", "spine_center_1")
                .Side("Center")
                .Joint("Set", "spine_01", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Set", "spine_02", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Set", "spine_03", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Set", "spine_04", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Set", "spine_05", bendAxis: "-Z", twistAxis: "+X")
                .Parent("pelvis_center_1", "Pelvis");

        // Leg Module: leg_left_1
        rig.Module("Leg", "leg_left_1")
                .Side("Left")
                .Joint("Chain", "thigh_r", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Chain", "calf_r", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Chain", "foot_r", bendAxis: "-Z", twistAxis: "+Y")
                .Joint("Ball", "ball_r", bendAxis: "-Z", twistAxis: "+X")
                .StringOption("ForwardDirection", "+Z")
                .StringOption("Side", "Left")
                .FloatOption("footBackOffset", 0.0001f)
                .FloatOption("footFrontOffset", 7.6752f)
                .FloatOption("footFrontRadius", 1.38155f)
                .FloatOption("footLateralOffset", 1.38155f)
                .FloatOption("footMedialOffset", 1.38155f)
                .FloatOption("footMedialSign", -1f)
                .FloatOption("footRearRadius", 1.38155f)
                .Parent("pelvis_center_1", "Pelvis");

        // Leg Module: leg_right_1
        rig.Module("Leg", "leg_right_1")
                .Side("Right")
                .Joint("Chain", "thigh_l", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Chain", "calf_l", bendAxis: "-Z", twistAxis: "-X")
                .Joint("Chain", "foot_l", bendAxis: "-Z", twistAxis: "-Y")
                .Joint("Ball", "ball_l", bendAxis: "-Z", twistAxis: "+X")
                .StringOption("ForwardDirection", "+Z")
                .StringOption("Side", "Right")
                .FloatOption("footBackOffset", 0.0001f)
                .FloatOption("footFrontOffset", 7.67522f)
                .FloatOption("footFrontRadius", 1.38156f)
                .FloatOption("footLateralOffset", 1.38156f)
                .FloatOption("footMedialOffset", 1.38156f)
                .FloatOption("footMedialSign", 1f)
                .FloatOption("footRearRadius", 1.38156f)
                .Parent("pelvis_center_1", "Pelvis");

        // FKSet Module: twist_left_5
        rig.Module("FKSet", "twist_left_5")
                .Side("Left")
                .Joint("Set", "thigh_twist_01_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_left_1", "Start");

        // FKSet Module: twist_right_5
        rig.Module("FKSet", "twist_right_5")
                .Side("Right")
                .Joint("Set", "thigh_twist_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_right_1", "Start");

        // FKSet Module: twist_left_6
        rig.Module("FKSet", "twist_left_6")
                .Side("Left")
                .Joint("Set", "thigh_twist_02_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_left_1", "Start");

        // FKSet Module: twist_right_6
        rig.Module("FKSet", "twist_right_6")
                .Side("Right")
                .Joint("Set", "thigh_twist_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_right_1", "Start");

        // FKSet Module: twist_left_7
        rig.Module("FKSet", "twist_left_7")
                .Side("Left")
                .Joint("Set", "calf_twist_02_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_left_1", "Middle1");

        // FKSet Module: twist_right_7
        rig.Module("FKSet", "twist_right_7")
                .Side("Right")
                .Joint("Set", "calf_twist_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_right_1", "Middle1");

        // FKSet Module: twist_left_8
        rig.Module("FKSet", "twist_left_8")
                .Side("Left")
                .Joint("Set", "calf_twist_01_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_left_1", "Middle1");

        // FKSet Module: twist_right_8
        rig.Module("FKSet", "twist_right_8")
                .Side("Right")
                .Joint("Set", "calf_twist_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("leg_right_1", "Middle1");

        // Head Module: head_center_1
        rig.Module("Head", "head_center_1")
                .Side("Center")
                .Joint("Head", "head", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Neck", "neck_01", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Neck", "neck_02", bendAxis: "-Z", twistAxis: "+X")
                .Joint("AimOrigin", "head", bendAxis: "-Z", twistAxis: "+X")
                .Parent("spine_center_1", "End1");

        // FKSet Module: clavicle_right_1
        rig.Module("FKSet", "clavicle_right_1")
                .Side("Right")
                .Joint("Set", "clavicle_l", bendAxis: "-Y", twistAxis: "+X")
                .Parent("spine_center_1", "End1");

        // FKSet Module: clavicle_left_1
        rig.Module("FKSet", "clavicle_left_1")
                .Side("Left")
                .Joint("Set", "clavicle_r", bendAxis: "-Y", twistAxis: "-X")
                .Parent("spine_center_1", "End1");

        // Limb Module: arm_right_1
        rig.Module("Limb", "arm_right_1")
                .Side("Right")
                .Joint("Chain", "upperarm_l", bendAxis: "+Y", twistAxis: "+X")
                .Joint("Chain", "lowerarm_l", bendAxis: "-Z", twistAxis: "+X")
                .Joint("Chain", "hand_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("clavicle_right_1", "Start1");

        // Limb Module: arm_left_1
        rig.Module("Limb", "arm_left_1")
                .Side("Left")
                .Joint("Chain", "upperarm_r", bendAxis: "+Y", twistAxis: "-X")
                .Joint("Chain", "lowerarm_r", bendAxis: "-Z", twistAxis: "-X")
                .Joint("Chain", "hand_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("clavicle_left_1", "Start1");

        // FKSet Module: twist_right_1
        rig.Module("FKSet", "twist_right_1")
                .Side("Right")
                .Joint("Set", "upperarm_twist_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "Start");

        // FKSet Module: twist_left_1
        rig.Module("FKSet", "twist_left_1")
                .Side("Left")
                .Joint("Set", "upperarm_twist_01_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "Start");

        // FKSet Module: twist_right_2
        rig.Module("FKSet", "twist_right_2")
                .Side("Right")
                .Joint("Set", "upperarm_twist_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "Start");

        // FKSet Module: twist_left_2
        rig.Module("FKSet", "twist_left_2")
                .Side("Left")
                .Joint("Set", "upperarm_twist_02_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "Start");

        // FKSet Module: twist_right_3
        rig.Module("FKSet", "twist_right_3")
                .Side("Right")
                .Joint("Set", "lowerarm_twist_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "Middle1");

        // FKSet Module: twist_left_3
        rig.Module("FKSet", "twist_left_3")
                .Side("Left")
                .Joint("Set", "lowerarm_twist_02_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "Middle1");

        // FKSet Module: twist_right_4
        rig.Module("FKSet", "twist_right_4")
                .Side("Right")
                .Joint("Set", "lowerarm_twist_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "Middle1");

        // FKSet Module: twist_left_4
        rig.Module("FKSet", "twist_left_4")
                .Side("Left")
                .Joint("Set", "lowerarm_twist_01_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "Middle1");

        // FKSet Module: index_finger_left_1_fk
        rig.Module("FKSet", "index_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "index_metacarpal_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "index_01_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "index_02_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "index_03_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "End");

        // FKSet Module: index_finger_right_1_fk
        rig.Module("FKSet", "index_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "index_metacarpal_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "index_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "index_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "index_03_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "End");

        // FKSet Module: thumb_finger_right_1_fk
        rig.Module("FKSet", "thumb_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "thumb_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "thumb_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "thumb_03_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "End");

        // FKSet Module: thumb_finger_left_1_fk
        rig.Module("FKSet", "thumb_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "thumb_01_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "thumb_02_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "thumb_03_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "End");

        // FKSet Module: middle_finger_left_1_fk
        rig.Module("FKSet", "middle_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "middle_metacarpal_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "middle_01_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "middle_02_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "middle_03_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "End");

        // FKSet Module: middle_finger_right_1_fk
        rig.Module("FKSet", "middle_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "middle_metacarpal_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "middle_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "middle_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "middle_03_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "End");

        // FKSet Module: ring_finger_left_1_fk
        rig.Module("FKSet", "ring_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "ring_metacarpal_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "ring_01_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "ring_02_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "ring_03_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "End");

        // FKSet Module: ring_finger_right_1_fk
        rig.Module("FKSet", "ring_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "ring_metacarpal_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "ring_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "ring_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "ring_03_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "End");

        // FKSet Module: little_finger_right_1_fk
        rig.Module("FKSet", "little_finger_right_1_fk")
                .Side("Right")
                .Joint("Set", "pinky_metacarpal_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "pinky_01_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "pinky_02_l", bendAxis: "+Z", twistAxis: "+X")
                .Joint("Set", "pinky_03_l", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_right_1", "End");

        // FKSet Module: little_finger_left_1_fk
        rig.Module("FKSet", "little_finger_left_1_fk")
                .Side("Left")
                .Joint("Set", "pinky_metacarpal_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "pinky_01_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "pinky_02_r", bendAxis: "+Z", twistAxis: "-X")
                .Joint("Set", "pinky_03_r", bendAxis: "+Z", twistAxis: "+X")
                .Parent("arm_left_1", "End");
    }
}
