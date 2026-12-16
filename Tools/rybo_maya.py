"""Build the Shadyport C2 runners in Blender 4.5.

blender -b --python-exit-code 1 --python Tools/rybo_maya.py -- Rybo
blender -b --python-exit-code 1 --python Tools/rybo_maya.py -- Maya .artifacts/<run>
The optional existing directory receives the studio validation render.
"""
import json
import math
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Quaternion, Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Assets/Personagens/Estudos/Barro"
FACE = Vector((0, -1, 0))
RIGHT = Vector((1, 0, 0))
UP = Vector((0, 0, 1))
TAU = math.tau


def shader(name, hex_color, roughness=.73, metallic=0):
    def linear(channel):
        channel /= 255
        return channel / 12.92 if channel <= .04045 else ((channel + .055) / 1.055) ** 2.4

    material = bpy.data.materials.new(name)
    material.diffuse_color = (*(linear(ch) for ch in bytes.fromhex(hex_color)), 1.0)
    material.use_nodes = True
    bsdf = material.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = material.diffuse_color
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    return material


def smoothstep(start, end, value):
    t = min(1.0, max(0.0, (value - start) / (end - start)))
    return t * t * (3 - 2 * t)


def influence(first, second, t):
    return {first: 1 - t, second: t}


def catmull(a, b, c, d, t):
    return .5 * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t**2
                 + (-a + 3 * b - 3 * c + d) * t**3)


class Runner:
    def __init__(self, name):
        self.name = name
        self.maya = name == "Maya"
        self.parts = []
        self.rig = None
        self.palette = {}
        palette = {
            "Skin": ("B9724E" if self.maya else "CD8B63", .68, 0),
            "Warm skin": ("A75641" if self.maya else "B86D52", .72, 0),
            "Nose and lip": ("AA5345" if self.maya else "B76651", .67, 0),
            "Lower lip": ("C57963" if self.maya else "C87E65", .68, 0),
            "Mouth": ("451E23", .8, 0),
            "Enamel": ("FFF2DF", .48, 0),
            "Eye white": ("F9EEDF", .4, 0),
            "Iris": ("553520" if self.maya else "52604D", .46, 0),
            "Iris centre": ("251E1A", .49, 0),
            "Catchlight": ("FFF7E9", .35, 0),
            "Hair": ("32231F" if self.maya else "452D25", .71, 0),
            "Hair ridges": ("3B2A25" if self.maya else "50362B", .74, 0),
            "Hair groove": ("372722" if self.maya else "473026", .78, 0),
            "Brow": ("3B231D" if self.maya else "4F3026", .8, 0),
            "Jacket": ("74BEA3" if self.maya else "E77B66", .79, 0),
            "Knit": ("4D937F" if self.maya else "B74C3F", .87, 0),
            "Knit ridges": ("589D86" if self.maya else "C65A4A", .88, 0),
            "Jacket stitch": ("64AA90" if self.maya else "CE6859", .84, 0),
            "Cream": ("E8E6D8" if self.maya else "F1DBB5", .79, 0),
            "Tee": ("DDD5C4" if self.maya else "F1DFBF", .88, 0),
            "Trousers": ("494362" if self.maya else "3A4956", .83, 0),
            "Trouser stitch": ("514A6B" if self.maya else "465866", .89, 0),
            "Trouser knit": ("3D3854" if self.maya else "2C3B48", .87, 0),
            "Mesh": ("DDDAD0" if self.maya else "C8AE86", .85, 0),
            "Suede": ("F3E9D7" if self.maya else "A95445", .82, 0),
            "Sole": ("EDE6DA" if self.maya else "E8C9A6", .85, 0),
            "Tread": ("BDB1A5" if self.maya else "886454", .9, 0),
            "Lace": ("F4EDE0" if self.maya else "EBD7B6", .85, 0),
            "Hardware": ("DBA365", .48, .42),
            "Badge": ("264F56", .77, 0),
        }
        for label, (color, roughness, metallic) in palette.items():
            self.palette[label] = shader(label, color, roughness, metallic)

    def mesh(self, name, vertices, faces, material, weights):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(vertices, [], faces)
        mesh.update()
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(self.palette[material])
        for face in mesh.polygons:
            face.use_smooth = True
        self.bind(obj, weights)
        return obj

    def bind(self, obj, weights):
        if isinstance(weights, str):
            weights = [{weights: 1.0}] * len(obj.data.vertices)
        groups = {}
        for index, row in enumerate(weights):
            for name, value in row.items():
                if value > .0001:
                    if name not in groups:
                        groups[name] = obj.vertex_groups.new(name=name)
                    groups[name].add([index], value, "REPLACE")
        obj.parent = self.rig
        self.parts.append(obj)

    def loft(self, name, rings, material, weights, subdiv=1):
        size = len(rings[0])
        last = size * (len(rings) - 1)
        faces = [tuple(reversed(range(size))), tuple(range(last, last + size))]
        for start in range(0, last, size):
            for index in range(size):
                a, b = start + index, start + (index + 1) % size
                faces.append((a, b, b + size, a + size))
        if not isinstance(weights, str):
            weights = [row for row in weights for _ in range(size)]
        obj = self.mesh(name, [v for ring in rings for v in ring], faces, material, weights)
        if subdiv:
            modifier = obj.modifiers.new("Rounded forms", "SUBSURF")
            modifier.levels = subdiv
            bpy.context.view_layer.objects.active = obj
            bpy.ops.object.modifier_apply(modifier=modifier.name)
        return obj

    def sweep(self, name, sections, material, weights, normal=FACE, sides=14, subdiv=1):
        points = [Vector(s[:3]) for s in sections]
        rings = []
        for i, point in enumerate(points):
            tangent = (points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]).normalized()
            a = (normal - tangent * normal.dot(tangent)).normalized()
            if a.length < .01:
                a = (RIGHT - tangent * RIGHT.dot(tangent)).normalized()
            b = tangent.cross(a)
            radius, width = sections[i][3:]
            rings.append([point + a * (radius * math.cos(j * TAU / sides))
                          + b * (width * math.sin(j * TAU / sides)) for j in range(sides)])
        return self.loft(name, rings, material, weights, subdiv)

    def profile(self, name, rows, material, weights, sides=32, subdiv=1, wrinkle=0):
        rings = []
        for i, (x, y, z, width, depth) in enumerate(rows):
            ring = []
            for j in range(sides):
                angle = j * TAU / sides
                fold = 1 + wrinkle * math.sin(5 * angle + i * .72) * math.sin(i * 2.2)
                ring.append((x + width * math.sin(angle) * fold,
                             y - depth * math.cos(angle) * fold, z))
            rings.append(ring)
        return self.loft(name, rings, material, weights, subdiv)

    def oval(self, name, xyz, radius, material, bone, tilt=0, sides=20, rings=12):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=sides, ring_count=rings, location=xyz)
        obj = bpy.context.object
        obj.name = name
        obj.scale = radius
        obj.rotation_euler.y = tilt
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        obj.data.materials.append(self.palette[material])
        for face in obj.data.polygons:
            face.use_smooth = True
        self.bind(obj, bone)
        return obj

    def line(self, name, points, radius, material, bone, normal=FACE):
        sections = [(*point, radius * taper, radius * taper) for point, taper in
                    zip(points, [.28] + [1.0] * (len(points) - 2) + [.28])]
        return self.sweep(name, sections, material, bone, normal, sides=8, subdiv=1)

    def skeleton(self):
        data = bpy.data.armatures.new(f"{self.name} Skeleton")
        self.rig = bpy.data.objects.new(self.name, data)
        bpy.context.collection.objects.link(self.rig)
        self.rig.show_in_front = True
        bpy.context.view_layer.objects.active = self.rig
        self.rig.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")

        def bone(name, start, end, parent=None):
            new = data.edit_bones.new(name)
            new.head, new.tail = start, end
            if parent:
                new.parent = data.edit_bones[parent]
            return new

        bone("root", (0, 0, 0), (0, 0, .13)).use_deform = False
        bone("pelvis", (0, 0, .875), (0, 0, 1.035), "root")
        bone("spine", (0, 0, 1.035), (0, 0, 1.22), "pelvis")
        bone("chest", (0, 0, 1.22), (0, 0, 1.385), "spine")
        bone("neck", (0, 0, 1.385), (0, 0, 1.47), "chest")
        bone("head", (0, 0, 1.47), (0, 0, 1.75), "neck")
        if self.maya:
            bone("ponytail", (-.016, .115, 1.728), (-.102, .237, 1.735), "head")
            bone("ponytail_tip", (-.102, .237, 1.735), (-.151, .316, 1.619), "ponytail")
        self.joints = {}
        for s, suffix in ((1, ".L"), (-1, ".R")):
            shoulder = (.179 if self.maya else .214, .005, 1.325)
            elbow = (.268 if self.maya else .298, -.006, 1.125)
            wrist = (.317 if self.maya else .348, -.036, .964)
            hip = (.103 if self.maya else .114, 0, .904)
            knee = (.121 if self.maya else .129, -.023, .530)
            ankle = (.130 if self.maya else .147, .006, .138)
            j = [(x * s, y, z) for x, y, z in (shoulder, elbow, wrist, hip, knee, ankle)]
            shoulder, elbow, wrist, hip, knee, ankle = j
            self.joints[suffix] = j
            bone("clavicle" + suffix, (.046 * s, 0, 1.345), shoulder, "chest")
            bone("upper_arm" + suffix, shoulder, elbow, "clavicle" + suffix)
            bone("forearm" + suffix, elbow, wrist, "upper_arm" + suffix)
            bone("hand" + suffix, wrist, (wrist[0] + .013 * s, -.051, .878), "forearm" + suffix)
            bone("thigh" + suffix, hip, knee, "pelvis")
            bone("shin" + suffix, knee, ankle, "thigh" + suffix)
            bone("foot" + suffix, ankle, (ankle[0], -.095, .08), "shin" + suffix)
            bone("toe" + suffix, (ankle[0], -.095, .08), (ankle[0], -.172, .057), "foot" + suffix)
        bpy.ops.object.mode_set(mode="OBJECT")

    def knit(self, name, center, width, depth, height, bone, material="Knit",
             rib="Knit ridges", axis=UP, count=26):
        center, axis = Vector(center), Vector(axis).normalized()
        self.sweep(name, [(*(center + axis * height * t), depth * r, width * r)
                          for t, r in ((-.51,.85),(-.49,.95),(-.33,1),(.34,1),(.49,.95),(.51,.87))],
                   material, bone, sides=count)
        a = (FACE - axis * axis.dot(FACE)).normalized()
        b = axis.cross(a)
        for i in range(count):
            angle = i * TAU / count
            radial = a * (depth * .993 * math.cos(angle)) + b * (width * .993 * math.sin(angle))
            p = center + radial
            self.line(name + " rib", [p + axis * height * t for t in (-.43,-.29,.29,.43)],
                      .0022, rib, bone, normal=radial.normalized())

    def torso(self):
        w = .185 if self.maya else .207
        bottom = 1.043 if self.maya else 1.005
        rows = [(0,.016,bottom,.122 if self.maya else .158,.087),
                (0,.017,bottom+.020,.144 if self.maya else .172,.102),
                (0,.014,1.128,.150 if self.maya else .178,.112),
                (0,.012,1.215,.165 if self.maya else .190,.127),
                (0,.007,1.286,w,.121),
                (0,.015,1.335,w*.95,.098),
                (0,.015,1.377,.119,.078),
                (0,.010,1.395,.064,.057)]
        self.profile("Canvas jacket shell", rows, "Jacket", [
            influence("spine", "chest", smoothstep(1.150, 1.310, z)) for _,_,z,_,_ in rows],
            sides=40, subdiv=2, wrinkle=.035)
        self.profile("Undershirt hem", [(0,.012,bottom-.044,.120 if self.maya else .143,.084),
                     (0,.012,bottom-.032,.125 if self.maya else .150,.089),
                     (0,.012,bottom+.020,.125 if self.maya else .150,.087)], "Tee", "spine")
        self.knit("Jacket waistband", (0,.015,bottom+.016), .143 if self.maya else .165,
                  .103, .052, "spine", count=42)
        self.oval("Neck", (0,0,1.413), (.061,.054,.096), "Skin", "neck")
        self.knit("Stand collar", (0,.004,1.389), .081 if self.maya else .078, .066,
                  .048 if self.maya else .039, "chest", count=28)

        def trace(z, angle, offset=.003):
            below, above = next(((a,b) for a,b in zip(rows, rows[1:]) if a[2] <= z <= b[2]),
                                (rows[-2], rows[-1]))
            t = (z - below[2]) / (above[2] - below[2])
            y = (1-t) * below[1] + t * above[1]
            width = (1-t) * below[3] + t * above[3] + offset
            depth = (1-t) * below[4] + t * above[4] + offset
            return (width * math.sin(angle), y-depth*math.cos(angle), z)

        if self.maya:
            for back in (False, True):
                vertices = []
                for i in range(33):
                    theta = -1.42 + i * 2.84 / 32
                    center = 1.214 + theta * .071
                    angle = math.pi - theta if back else theta
                    vertices += [trace(center - .026, angle, .003), trace(center + .026, angle, .003)]
                faces = [(i,i+2,i+3,i+1) for i in range(0,len(vertices)-2,2)]
                self.mesh("Diagonal canvas panel", vertices, faces, "Cream",
                          [influence("spine", "chest", smoothstep(1.150,1.310,v[2])) for v in vertices])
                for side in (0,1):
                    outline = vertices[side::2]
                    self.line("Sash topstitch", outline, .00115, "Tee", "chest")
        else:
            strip = [(0,-.091,1.023), (0,-.094,1.067), (0,-.109,1.134),
                     (0,-.121,1.216), (0,-.119,1.279), (0,-.101,1.335), (0,-.061,1.406)]
            for s in (-1,1):
                self.line("Zip tape", [(s*.010,y-.003,z) for _,y,z in strip], .007, "Knit", "chest")
            self.line("Zip teeth", [(x,y-.005,z) for x,y,z in strip], .0035, "Cream", "chest")
            self.oval("Zip slider", (0,-.123,1.273), (.008,.005,.014), "Hardware", "chest")
            self.line("Zip pull", [(0,-.128,1.274),(.003,-.132,1.267),(.006,-.133,1.251),
                                  (.008,-.132,1.247)], .003, "Hardware", "chest")
            for s in (-1,1):
                self.line("Slanted pocket welt", [(s*.072,-.101,1.076),(s*.098,-.098,1.082),
                          (s*.126,-.081,1.110),(s*.151,-.061,1.129)], .005, "Knit", "spine")
            point = (.101,-.106,1.264)
            self.oval("Harbour club patch", point, (.031,.006,.026), "Cream", "chest", tilt=-.21)
            self.oval("Harbour club enamel", (.101,-.112,1.264), (.024,.003,.020), "Badge", "chest")
            self.line("Embroidered tide", [(.082,-.115,1.260),(.091,-.117,1.270),(.100,-.117,1.261),
                                          (.108,-.117,1.267),(.119,-.115,1.270)], .003, "Cream", "chest")

    def limbs(self):
        p = .171 if self.maya else .177
        self.profile("Jogger seat", [(0,.026,.822,p*.74,.070),(0,.022,.852,p*.92,.096),
                     (0,.020,.906,p*1.14,.111),(0,.017,.953,p*1.04,.103),
                     (0,.017,.985,p*.88,.092),(0,.017,.999,p*.83,.086)],
                     "Trousers", "pelvis", sides=36, subdiv=2)
        self.knit("Drawstring waist", (0,.013,.991), .144 if self.maya else .154,
                  .093, .033, "pelvis", "Trouser knit", "Trouser stitch", count=36)
        if self.maya:
            self.line("Drawcord knot", [(-.022,-.081,.991),(-.008,-.087,.985),(0,-.089,.988),
                                       (.010,-.086,.979),(.019,-.082,.989)], .0035, "Lace", "pelvis")
        for suffix, joints in self.joints.items():
            shoulder, elbow, wrist, hip, knee, ankle = map(Vector, joints)
            sign = 1 if suffix == ".L" else -1
            arm = [(*shoulder.lerp(elbow,t), r, w) for t,r,w in
                   ((-.25,.054,.069),(-.13,.089,.092),(.07,.096,.097),(.32,.092,.091),
                    (.63,.077,.077),(.84,.072,.064),(1.00,.065,.060))]
            end = .92 if self.maya else 1
            arm += [(*elbow.lerp(wrist,t*end), r, w) for t,r,w in
                    ((.19,.067,.067),(.36,.067,.067),(.56,.058,.057),
                     (.72,.059,.055),(.89,.043,.045),(1.00,.038,.040))]
            self.sweep("Articulated jacket sleeve"+suffix, arm, "Jacket", [
                influence("upper_arm"+suffix,"forearm"+suffix,1-smoothstep(1.073,1.174,row[2]))
                for row in arm], sides=24, subdiv=2)
            cuff = elbow.lerp(wrist,end-.04)
            self.knit("Sleeve cuff"+suffix, cuff, .044,.045,.040,"forearm"+suffix,
                      axis=wrist-elbow, count=22)
            if not self.maya:
                for offset in (-.022,.022):
                    path = [(x + sign * .007,y-.063,z+offset) for x,y,z in
                            [shoulder.lerp(elbow,t) for t in (.26,.37,.45,.52)]]
                    self.line("Sleeve trim"+suffix,path,.0048,"Cream","upper_arm"+suffix)
            self.hand(suffix, sign, wrist)

            sections = [(*hip.lerp(knee,t), r, w) for t,r,w in
                        ((-.12,.089,.069),(-.05,.112,.094),(.13,.118,.100),
                         (.31,.104,.082),(.55,.088,.071),(.78,.069,.062),
                         (.94,.071,.061),(1,.067,.062))]
            sections += [(*knee.lerp(ankle,t),r,w) for t,r,w in
                         ((.10,.067,.062),(.25,.073,.064),(.40,.070,.062),
                          (.61,.060,.053),(.76,.051,.049),(.82,.055,.048),
                          (.91,.046,.045),(.97,.043,.043))]
            self.sweep("Continuous trouser leg"+suffix,sections,"Trousers",[
                influence("thigh"+suffix,"shin"+suffix,1-smoothstep(.467,.600,row[2]))
                for row in sections], sides=28, subdiv=2)
            seam = [(*[x+sign*(w-.004),y-.023,z],.00165,.00165)
                    for x,y,z,_,w in sections[1:-1]]
            self.sweep("Flat fell seam"+suffix,seam,"Trouser stitch",[
                influence("thigh"+suffix,"shin"+suffix,1-smoothstep(.467,.600,row[2]))
                for row in seam], normal=RIGHT, sides=8)
            self.knit("Ankle rib"+suffix, knee.lerp(ankle,.937),.047,.048,.045,
                      "shin"+suffix,"Trouser knit","Trouser stitch",axis=ankle-knee,count=22)
            self.shoe(suffix, sign, ankle.x)

    def weld_garment(self, name, prefixes, trousers=False):
        pieces = [obj for obj in self.parts if obj.name.startswith(prefixes)]
        self.parts = [obj for obj in self.parts if obj not in pieces]
        bpy.ops.object.select_all(action="DESELECT")
        for obj in pieces:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = pieces[0]
        bpy.ops.object.join()
        obj = bpy.context.object
        obj.name = name
        obj.vertex_groups.clear()
        obj.data.remesh_voxel_size = .0065 if trousers else .0057
        bpy.ops.object.voxel_remesh()
        smooth = obj.modifiers.new("Soften cloth junctions", "SMOOTH")
        smooth.factor = .9
        smooth.iterations = 6
        bpy.ops.object.modifier_apply(modifier=smooth.name)
        mat = self.palette["Trousers" if trousers else "Jacket"]
        obj.data.materials.clear()
        obj.data.materials.append(mat)
        weights = []
        for vertex in obj.data.vertices:
            x, _, z = vertex.co
            side = ".L" if x >= 0 else ".R"
            x = abs(x)
            if trousers:
                body = smoothstep(.807,.949,z)
                shin = 1-smoothstep(.467,.600,z)
                row = {"pelvis":body, "thigh"+side:(1-body)*(1-shin), "shin"+side:(1-body)*shin}
            else:
                shoulder = .179 if self.maya else .214
                sleeve = smoothstep(shoulder-.034,shoulder+.041,x)
                forearm = 1-smoothstep(1.073,1.174,z)
                chest = smoothstep(1.150,1.310,z)
                row = {"spine":(1-sleeve)*(1-chest), "chest":(1-sleeve)*chest,
                       "upper_arm"+side:sleeve*(1-forearm), "forearm"+side:sleeve*forearm}
            weights.append(row)
        for face in obj.data.polygons:
            face.use_smooth = True
        self.bind(obj, weights)

    def hand(self, suffix, sign, wrist):
        x,y,z = wrist
        bone = "hand"+suffix
        self.sweep("Palm"+suffix, [(x,y,z+.016,.027,.028),
                    (x+.006*sign,y-.002,z-.016,.031,.036),
                    (x+.014*sign,y-.005,z-.049,.032,.041),
                    (x+.015*sign,y-.012,z-.068,.027,.037),
                    (x+.018*sign,y-.015,z-.074,.017,.024)], "Skin", bone, sides=20, subdiv=2)
        for index, (dx,length) in enumerate(((-.027,.049),(-.006,.058),(.016,.052),(.036,.039))):
            start = x + (dx + .011) * sign
            r = .0135 - index*.0008
            base_z = z-.059 + (.006 if index == 3 else 0)
            rows = [(start,y-.010,base_z+.011,r*.84,r*.9),
                    (start+sign*.003,y-.012,base_z-.010,r,r),
                    (start+sign*.004,y-.018,base_z-length*.60,r*.94,r*.94),
                    (start+sign*.003,y-.030,base_z-length*.89,r*.91,r*.88),
                    (start+sign*.002,y-.040,base_z-length,r*.71,r*.77),
                    (start+sign*.002,y-.043,base_z-length*.99,r*.27,r*.33)]
            self.sweep("Curled digit"+suffix,rows,"Skin",bone,sides=12,subdiv=2)
        self.sweep("Thumb"+suffix, [(x-sign*.020,y-.001,z-.018,.015,.017),
                    (x-sign*.035,y-.016,z-.033,.019,.019),
                    (x-sign*.039,y-.031,z-.052,.016,.016),
                    (x-sign*.034,y-.044,z-.065,.013,.014),
                    (x-sign*.025,y-.047,z-.071,.007,.008)], "Skin",bone,sides=14,subdiv=2)
        for k in range(2):
            self.line("Palm crease"+suffix, [(x+sign*dx,y-.029-k*.003,z-dz-k*.008)
                      for dx,dz in ((-.019,.034),(-.004,.045),(.013,.046),(.029,.039))],
                      .0010,"Warm skin",bone)

    def shoe(self, suffix, sign, x):
        bone = "foot"+suffix
        self.oval("Sock"+suffix,(x,.005,.141),(.044,.045,.045),"Cream",bone)
        def stack(name, values, material):
            rows = [(x,y,z,w * (1 if self.maya else 1.07),d) for y,z,w,d in values]
            return self.profile(name+suffix,rows,material,bone,sides=36,subdiv=1)
        stack("Outsole",[( -.051,0,.066,.131),(-.051,0,.067,.132),(-.053,.006,.071,.137),
                        (-.054,.015,.074,.138),(-.052,.024,.073,.137)],"Tread")
        stack("Moulded rubber midsole",[(-.052,.014,.072,.137),(-.053,.021,.074,.139),
                        (-.054,.036,.075,.137),(-.054,.046,.072,.132),
                        (-.054,.052,.065,.124)],"Sole")
        stack("Trainer upper",[(-.052,.038,.067,.129),(-.054,.054,.070,.130),
                        (-.049,.076,.064,.117),(-.030,.094,.056,.091),
                        (-.006,.115,.051,.063),(.005,.145,.045,.047),
                        (.005,.152,.038,.038)],"Suede")
        self.oval("Vamp panel"+suffix,(x,-.127,.075),(.051,.052,.019),"Mesh",bone,sides=24)
        self.sweep("Padded tongue"+suffix,[(x,-.127,.082,.008,.024),(x,-.111,.090,.010,.030),
                   (x,-.087,.108,.009,.029),(x,-.064,.128,.010,.028),
                   (x,-.040,.150,.008,.024),(x,-.031,.154,.005,.019)],"Mesh",bone,normal=UP)
        for row in range(4):
            y = -.113 + row*.018
            z = .097 + row*.013
            self.line("Flat lace"+suffix,[(x-.025,y+.001,z-.005),(x-.016,y,z+.003),
                      (x+.009,y-.003,z+.005),(x+.025,y-.007,z-.001)],.0030,"Lace",bone,UP)
        for s in (-1,1):
            self.line("Sneaker wave"+suffix,[(x+s*.050,-.123,.059),(x+s*.061,-.074,.070),
                      (x+s*.061,-.029,.081),(x+s*.047,.016,.102)],.0072,
                      "Knit" if self.maya else "Cream",bone,RIGHT)
        self.line("Heel loop"+suffix,[(x,.043,.129),(x,.048,.158),(x,.055,.165),
                  (x,.060,.156),(x,.054,.139)],.005,"Knit",bone,RIGHT)
        for i in range(5):
            y = -.153 + i*.039
            self.line("Moulded sidewall"+suffix,[(x+sign*.061,y,.017),(x+sign*.066,y,.023),
                      (x+sign*.069,y+.005,.027)],.0024,"Tread",bone,RIGHT)

    def face(self):
        scale = .96 if self.maya else 1.02
        self.skull = [(1.449,.012,.021,-.009),(1.458,.038,.049,-.015),
                      (1.479,.070,.074,-.021),(1.511,.100,.092,-.018),
                      (1.545,.120,.103,-.012),(1.580,.129,.107,-.004),
                      (1.618,.132,.107,.005),(1.655,.129,.106,.011),
                      (1.696,.117,.099,.016),(1.727,.096,.083,.017),
                      (1.753,.065,.060,.015),(1.769,.029,.035,.012),(1.775,.004,.008,.010)]
        self.skull = [(z,w*scale*(1 if self.maya else 1+.115*(1-smoothstep(1.507,1.575,z))),d,y)
                      for z,w,d,y in self.skull]

        def at(z):
            for i, (start,end) in enumerate(zip(self.skull,self.skull[1:])):
                if z <= end[0]:
                    a, d = self.skull[max(0,i-1)], self.skull[min(len(self.skull)-1,i+2)]
                    t = min(1,max(0,(z-start[0])/(end[0]-start[0])))
                    return [catmull(a[k],start[k],end[k],d[k],t) for k in (1,2,3)]
            return self.skull[-1][1:]

        def relief(x,z):
            cheeks = .012 * math.exp(-((abs(x)-.083)/.035)**2-((z-1.552)/.030)**2)
            sockets = -.010 * math.exp(-((abs(x)-.055)/.033)**2-((z-1.594)/.024)**2)
            bridge = .025 * math.exp(-(x/.019)**2-((z-1.570)/.039)**2)
            tip = .033 * math.exp(-(x/.022)**2-((z-1.551)/.016)**2)
            lips = .005 * math.exp(-(x/.047)**2-((z-1.515)/.025)**2)
            return cheeks + sockets + bridge + tip + lips

        def face_y(x,z,offset=0):
            w,d,y = at(z)
            cos = math.sqrt(max(.0,1-(x/w)**2))
            return y - d * cos - relief(x,z) * cos**2 - offset

        rings = []
        for i in range(77):
            z = self.skull[0][0] + (self.skull[-1][0] - self.skull[0][0]) * i/76
            w,d,y = at(z)
            ring = []
            for j in range(112):
                theta = TAU*j/112
                x = w*math.sin(theta)
                ring.append((x,face_y(x,z) if math.cos(theta)>=0 else y-d*math.cos(theta),z))
            rings.append(ring)
        self.loft("Sculpted face",rings,"Skin","head",subdiv=0)

        for s in (-1,1):
            x = s*(.127 if self.maya else .135)
            self.oval("Ear helix",(x,.004,1.569),(.030,.022,.043),"Skin","head",tilt=s*.20)
            self.oval("Ear bowl",(x+s*.008,-.015,1.569),(.017,.007,.026),"Warm skin","head",tilt=s*.26)
            self.line("Ear antihelix",[(x+s*.015,-.018,1.588),(x+s*.003,-.023,1.589),
                      (x-s*.004,-.025,1.570),(x+s*.002,-.021,1.557)],.0052,"Skin","head")
            if self.maya or s == 1:
                self.oval("Ear stud",(x+s*.010,-.023,1.541),(.008,.006,.008),"Hardware","head")
            z = 1.543
            x = s*.020
            self.oval("Nose wing",(x,face_y(x,z)+.004,z),(.013,.010,.009),"Skin","head")
            self.oval("Nostril",(s*.019, face_y(s*.019,1.538,.003),1.538),
                      (.006,.0025,.0029),"Warm skin","head",tilt=s*.24,sides=16)

            cx = s*(.055 if self.maya else .056)
            cz = 1.591 + (s*.003 if self.maya else s*.002)
            half = .036 if self.maya else .034
            eye = []
            for j in range(40):
                t = j*TAU/40
                x = cx + half * math.cos(t)
                z = cz + (x-cx)*s*.082 + math.sin(t) * (.020 if math.sin(t)>0 else .013)
                eye.append((x,z))
            eye_rings = []
            for progress in (.04,.30,.57,.79,1):
                ring = []
                for x,z in eye:
                    px,pz = cx+(x-cx)*progress, cz+(z-cz)*progress
                    bulge = .014 * (1-progress**2) + .002
                    ring.append((px,face_y(px,pz,bulge),pz))
                eye_rings.append(ring)
            # The first rings cap the bulge and the outer rim fits the sculpted eye socket.
            ordered_rings = [list(reversed(ring)) for ring in eye_rings]
            self.loft("Almond sclera",ordered_rings,"Eye white","head",subdiv=0)
            upper = eye[:21]
            lower = eye[20:] + eye[:1]
            self.line("Upper lid",[(x,face_y(x,z,.005),z) for x,z in upper],
                      .0036 if self.maya else .003,"Brow","head")
            self.line("Lower waterline",[(x,face_y(x,z,.004),z) for x,z in lower],
                      .0027,"Lower lip","head")
            iris_x = cx + (.004 if self.maya else -.004)
            iy = face_y(iris_x,cz+.001,.015)
            self.oval("Iris",(iris_x,iy,cz+.001),(.016,.004,.016),"Iris","head",sides=24)
            self.oval("Pupil",(iris_x,iy-.003,cz+.001),(.0078,.0027,.010),"Iris centre","head")
            self.oval("Eye reflection",(iris_x-.005,iy-.006,cz+.006),(.004,.002,.004),"Catchlight","head",sides=12)
            self.oval("Eye reflection secondary",(iris_x+.005,iy-.006,cz-.004),(.0017,.001,.0017),"Catchlight","head",sides=12)
            asc = .006*s
            shapes = ((.018,1.625+asc,.002),(.030,1.631+asc,.006),
                      (.049,1.643+asc,.0077),(.070,1.642+asc,.0078),
                      (.090,1.633+asc,.006),(.102,1.624+asc,.001))
            self.sweep("Arched eyebrow",[(x*s,face_y(x*s,z,.005),z,r*.75,r)
                       for x,z,r in shapes],"Brow","head",sides=12,subdiv=2)
            for i in range(3 if self.maya else 5):
                x = s*(.067 + i*.0086)
                z = 1.549 + ((i*7)%4)*.003 + (s+1)*.001
                self.oval("Sun freckles",(x,face_y(x,z,.0003),z),
                          (.0018+(i%2)*.0004,.0008,.0016),"Warm skin","head",sides=12,rings=8)

        def smile(x, upper):
            u = x / (.054 if self.maya else .055)
            c = 1.511 + .008*u*u + (.007 if self.maya else -.007)*u
            return c + .004*(1-u*u) if upper else c - .014*(1-u*u)

        width = .054 if self.maya else .055
        xs = [-width + i*width/16 for i in range(33)]
        for label, top, bottom, mat, offset in (
            ("Smile cavity", lambda x: smile(x,True), lambda x: smile(x,False),"Mouth",.0037),
            ("Upper teeth", lambda x: smile(x,True)-.0007,
             lambda x: smile(x,True)-.0077*(1-(x/width)**2),"Enamel",.0051),
            ("Inner lip", lambda x: smile(x,False)+.0044*(1-(x/width)**2),
             lambda x: smile(x,False)+.0012,"Lower lip",.0052),
        ):
            vs = []
            for x in xs:
                for z in (bottom(x), top(x)):
                    vs.append((x,face_y(x,z,offset),z))
            self.mesh(label, vs,[(i,i+2,i+3,i+1) for i in range(0,len(vs)-2,2)], mat,"head")
        for is_upper, material, r in ((True,"Nose and lip",.0022),(False,"Lower lip",.0037)):
            self.line("Smile lip",[(x,face_y(x,smile(x,is_upper),.0045),smile(x,is_upper)) for x in xs],
                      r,material,"head")
        self.hair(at)

    def hair(self, at):
        # The hairline dips at the temples and wraps to the nape in a single cap.
        cap = []
        for k in range(23):
            t = k/22
            ring = []
            for j in range(80):
                theta = j*TAU/80
                c = math.cos(theta)
                front_edge = 1.503 + .173*max(c,0)**.46 + .036*max(-c,0)**2
                front_edge += .009*math.sin(2*theta+.6)*max(c,0)
                z_skin = front_edge + (1.772-front_edge) * math.sin(t*math.pi/2)
                w,d,y = at(z_skin)
                bulk = (.017 if self.maya else .022)*math.sin((.08+.88*t)*math.pi)
                ridge = .002*math.cos(15*theta + math.sin(t*4)*2) * math.sin(t*math.pi)
                x = (w + bulk + ridge)*math.sin(theta) + t*t*(.002 if self.maya else -.019)
                y -= (d+bulk+ridge)*math.cos(theta)
                z = z_skin + .009 + (.028 if self.maya else .052)*t**1.4
                ring.append((x,y,z))
            cap.append(ring)
        self.loft("Continuous hair cap",cap,"Hair","head",subdiv=1)
        if self.maya:
            locks = [
                [(-.112,-.055,1.590,.008,.012),(-.114,-.065,1.640,.019,.023),
                 (-.088,-.078,1.687,.022,.032),(-.055,-.099,1.710,.023,.032),
                 (-.014,-.098,1.722,.017,.024),(.031,-.052,1.752,.011,.015)],
                [(.111,-.051,1.606,.008,.011),(.112,-.064,1.650,.020,.023),
                 (.086,-.094,1.689,.022,.026),(.050,-.109,1.707,.023,.031),
                 (.021,-.102,1.726,.018,.022),(.006,-.065,1.751,.009,.012)],
                [(-.117,.040,1.593,.006,.011),(-.128,.021,1.653,.020,.023),
                 (-.109,-.011,1.704,.022,.025),(-.077,.009,1.744,.022,.020),
                 (-.048,.053,1.770,.018,.019),(-.031,.109,1.751,.014,.017)],
                [(.107,.061,1.591,.008,.010),(.133,.019,1.651,.019,.027),
                 (.112,.007,1.707,.023,.025),(.072,.020,1.756,.022,.022),
                 (.038,.060,1.786,.017,.020),(.004,.113,1.752,.013,.017)],
            ]
            for i,lock in enumerate(locks):
                self.sweep("Swept crown lock",lock,"Hair ridges" if i%2 else "Hair",
                           "head",normal=Vector((.45 if i%2 else -.45,-1,.3)),sides=20,subdiv=2)
            self.knit("Mint ponytail tie",(-.016,.134,1.744),.055,.052,.044,"ponytail",
                      "Jacket","Knit ridges",axis=(-.42,1,.20),count=22)
            tails = [
                [(-.018,.132,1.743,.039,.037),(-.043,.162,1.776,.064,.057),
                 (-.078,.207,1.815,.076,.057),(-.128,.259,1.781,.073,.065),
                 (-.168,.296,1.722,.059,.055),(-.203,.325,1.692,.044,.040),
                 (-.233,.326,1.701,.033,.026),(-.259,.311,1.741,.021,.022),
                 (-.262,.296,1.771,.005,.006)],
                [(-.019,.151,1.732,.037,.039),(-.040,.195,1.735,.055,.051),
                 (-.059,.237,1.727,.060,.061),(-.078,.281,1.682,.057,.058),
                 (-.114,.316,1.623,.040,.045),(-.153,.344,1.596,.034,.036),
                 (-.182,.350,1.606,.024,.024),(-.199,.338,1.645,.014,.017),
                 (-.193,.323,1.671,.003,.004)],
                [(-.032,.157,1.762,.019,.019),(-.063,.179,1.810,.038,.035),
                 (-.114,.204,1.821,.042,.034),(-.165,.246,1.783,.041,.035),
                 (-.215,.272,1.747,.031,.024),(-.251,.285,1.751,.022,.015),
                 (-.273,.274,1.793,.006,.006)],
            ]
            for i,tail in enumerate(tails):
                self.sweep("Loose ponytail wave",tail,"Hair" if i!=2 else "Hair ridges",
                           [influence("ponytail","ponytail_tip",smoothstep(.194,.311,s[1])) for s in tail],
                           normal=FACE if i==0 else UP,sides=22,subdiv=2)
        else:
            locks = [
                [(.116,-.036,1.631,.009,.012),(.111,-.055,1.686,.030,.039),
                 (.069,-.064,1.753,.042,.044),(.014,-.063,1.808,.047,.044),
                 (-.051,-.073,1.854,.047,.041),(-.108,-.106,1.855,.032,.030),
                 (-.145,-.101,1.823,.020,.023),(-.148,-.079,1.794,.007,.010)],
                [(.048,-.088,1.686,.011,.011),(.036,-.104,1.731,.036,.035),
                 (-.015,-.111,1.767,.038,.043),(-.070,-.119,1.789,.035,.034),
                 (-.115,-.116,1.778,.022,.022),(-.142,-.104,1.740,.008,.011)],
                [(.122,.041,1.622,.008,.012),(.133,.032,1.670,.023,.027),
                 (.114,.034,1.711,.027,.035),(.078,.050,1.755,.025,.037),
                 (.019,.060,1.787,.025,.039),(-.045,.074,1.795,.021,.024),
                 (-.085,.087,1.773,.007,.008)],
                [(-.114,.030,1.579,.006,.010),(-.120,.031,1.640,.023,.023),
                 (-.108,.021,1.700,.028,.027),(-.077,.034,1.762,.028,.029),
                 (-.090,.061,1.808,.023,.022),(-.124,.068,1.833,.007,.009)],
            ]
            for i,lock in enumerate(locks):
                self.sweep("Wind-swept quiff lock",lock,"Hair ridges" if i%2==0 else "Hair",
                           "head",normal=Vector((.27,-1,.25)),sides=22,subdiv=2)

    def actions(self):
        scene = bpy.context.scene
        scene.render.fps = 30
        scene.frame_start = 1
        scene.frame_end = 73
        self.rig.animation_data_create()

        def move(bone, xyz):
            return bone.bone.matrix_local.to_3x3().inverted() @ Vector(xyz)

        for name, length, running in (("Idle",72,False),("Run",24,True)):
            action = bpy.data.actions.new(name)
            action.use_fake_user = True
            self.rig.animation_data.action = action
            for i in range(9):
                frame = round(i*length/8)+1
                t = i*TAU/8
                for bone in self.rig.pose.bones:
                    bone.rotation_mode = "QUATERNION"
                    bone.rotation_quaternion = Quaternion()
                    bone.location = (0,0,0)

                def rotate(name, pitch=0, yaw=0, roll=0):
                    bone = self.rig.pose.bones[name]
                    bone.rotation_quaternion = (
                        Quaternion(move(bone,UP),math.radians(yaw)) @
                        Quaternion(move(bone,RIGHT),math.radians(pitch)) @
                        Quaternion(move(bone,FACE),math.radians(roll)))

                root = self.rig.pose.bones["root"]
                if running:
                    root.location = move(root,(.012*math.sin(t),0,.015+.033*(1-math.cos(2*t))*.5))
                    rotate("pelvis",pitch=-4,yaw=8*math.sin(t),roll=2*math.cos(t))
                    rotate("spine",pitch=-10,yaw=-9*math.sin(t))
                    rotate("chest",pitch=2,yaw=-9*math.sin(t),roll=-3*math.sin(t))
                    rotate("head",pitch=10,yaw=3*math.sin(t),roll=2*math.cos(t))
                    for suffix, phase in ((".L",t),(".R",t+math.pi)):
                        swing = math.cos(phase)
                        lifted = max(0,math.sin(phase))
                        rotate("thigh"+suffix,pitch=-14-41*swing)
                        rotate("shin"+suffix,pitch=13+66*lifted)
                        rotate("foot"+suffix,pitch=-7-18*lifted+8*swing)
                        rotate("toe"+suffix,pitch=-13*max(0,-swing))
                        rotate("upper_arm"+suffix,pitch=15+36*swing,roll=5 if suffix==".L" else -5)
                        rotate("forearm"+suffix,pitch=-73-16*swing)
                        rotate("hand"+suffix,pitch=-8+7*swing)
                    if self.maya:
                        rotate("ponytail",pitch=13+18*math.cos(2*t),yaw=11*math.sin(t))
                        rotate("ponytail_tip",pitch=10+25*math.sin(2*t-.7),yaw=8*math.cos(t))
                else:
                    rotate("spine",pitch=1.1*(1-math.cos(t)))
                    rotate("chest",roll=1.5*math.sin(t),yaw=1.0*math.sin(t))
                    rotate("head",pitch=.9*(1-math.cos(t)),yaw=3*math.sin(t),roll=-1.3*math.sin(t))
                    for sign,suffix in ((1,".L"),(-1,".R")):
                        rotate("upper_arm"+suffix,roll=sign*.9*math.sin(t))
                        rotate("forearm"+suffix,pitch=2.2*(1-math.cos(t)))
                        rotate("hand"+suffix,pitch=.8*math.sin(t))
                    if self.maya:
                        rotate("ponytail",pitch=2.6*math.cos(t),yaw=3*math.sin(t))
                        rotate("ponytail_tip",pitch=3.1*math.cos(t-.4),yaw=3*math.sin(t-.5))
                for bone in self.rig.pose.bones:
                    bone.keyframe_insert("rotation_quaternion",frame=frame,group=bone.name)
                    bone.keyframe_insert("location",frame=frame,group=bone.name)
            track = self.rig.animation_data.nla_tracks.new()
            track.name = name
            track.strips.new(name,1,action)
            track.mute = True
            self.rig.animation_data.action = None
        for bone in self.rig.pose.bones:
            bone.matrix_basis.identity()
        scene.frame_set(1)

    def build(self):
        self.skeleton()
        self.torso()
        self.limbs()
        self.weld_garment("Sculpted joggers", ("Jogger seat","Continuous trouser leg"), trousers=True)
        self.weld_garment("Sculpted jacket", ("Canvas jacket shell","Articulated jacket sleeve"))
        self.face()
        for obj in self.parts:
            modifier = obj.modifiers.new("Runner skin", "ARMATURE")
            modifier.object = self.rig
            modifier.use_deform_preserve_volume = False
        self.actions()

    def studio(self):
        scene = bpy.context.scene
        studio = bpy.data.collections.new("Studio")
        scene.collection.children.link(studio)

        def move(obj):
            for collection in list(obj.users_collection):
                collection.objects.unlink(obj)
            studio.objects.link(obj)
            return obj

        bpy.ops.mesh.primitive_plane_add(size=200, location=(0,0,-.0002))
        floor = move(bpy.context.object)
        floor.name = "Backdrop"
        floor.data.materials.append(shader("Studio clay", "4F6678", .89))

        def aim(obj, point):
            obj.rotation_euler = (Vector(point)-obj.location).to_track_quat("-Z","Y").to_euler()

        camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Portrait"))
        studio.objects.link(camera)
        camera.location = (-1.35 if self.maya else 1.05, -4.4, 1.86)
        aim(camera, (-.01, .025, .95))
        camera.data.type = "ORTHO"
        camera.data.ortho_scale = 2.19
        scene.camera = camera

        def light(name, location, energy, size, color):
            data = bpy.data.lights.new(name, "AREA")
            data.energy, data.shape, data.size, data.color = energy, "DISK", size, color
            obj = bpy.data.objects.new(name, data)
            studio.objects.link(obj)
            obj.location = location
            aim(obj,(0,0,1.08))

        light("Softbox",(-2.8,-3.9,4.7),280,3.8,(1,.87,.76))
        light("Fill",(2,-3,2.4),165,2.7,(.73,.86,1))
        light("Rim",(1.1,2.1,3.15),330,2.6,(1,.86,.72))
        scene.world = bpy.data.worlds.new("Sky")
        scene.world.use_nodes = True
        scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.31,.40,.48,1)
        scene.world.node_tree.nodes["Background"].inputs[1].default_value = .35
        scene.view_settings.view_transform = "AgX"
        scene.render.engine = "CYCLES"
        scene.cycles.device = "CPU"
        scene.cycles.samples = 18
        scene.cycles.use_denoising = True
        scene.render.threads_mode = "FIXED"
        scene.render.threads = 8
        scene.render.resolution_x = 620
        scene.render.resolution_y = 840
        scene.render.resolution_percentage = 100
        scene.render.image_settings.file_format = "PNG"
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type == "VIEW_3D":
                    area.spaces.active.region_3d.view_perspective = "CAMERA"
        return scene

    def export(self, render_dir):
        scene = self.studio()
        bpy.ops.object.select_all(action="DESELECT")
        self.rig.select_set(True)
        bpy.context.view_layer.objects.active = self.rig
        bpy.context.preferences.filepaths.save_version = 0
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT / (self.name+".blend")),compress=True)
        if render_dir:
            scene.render.filepath = str(render_dir / (self.name+".png"))
            bpy.ops.render.render(write_still=True)

        self.rig.select_set(False)
        for obj in self.parts:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = self.parts[0]
        bpy.ops.object.join()
        skin = bpy.context.object
        skin.name = self.name + "_Body"
        self.rig.select_set(True)
        def glb(path):
            bpy.ops.export_scene.gltf(filepath=str(path),use_selection=True,export_yup=True,
                                      export_format="GLB",export_animation_mode="NLA_TRACKS",
                                      export_force_sampling=True,export_anim_slide_to_zero=True,
                                      export_optimize_animation_size=True)

        full = OUT / (self.name+".glb")
        glb(full)
        web = OUT / "Web" / full.name
        web.parent.mkdir(exist_ok=True)
        source_triangles = sum(len(face.vertices) - 2 for face in skin.data.polygons)
        decimate = skin.modifiers.new("Web geometry", "DECIMATE")
        decimate.ratio = min(1.0, 49000/source_triangles)
        bpy.ops.object.modifier_move_up(modifier=decimate.name)
        bpy.ops.object.modifier_apply(modifier=decimate.name)
        glb(web)
        if render_dir:
            scene.render.filepath = str(render_dir / (self.name+"-Web.png"))
            bpy.ops.render.render(write_still=True)
        validate(full)
        validate(web)


def validate(path):
    with path.open("rb") as file:
        magic, version, length, chunk, kind = struct.unpack("<4sIIII",file.read(20))
        assert (magic,version,length,kind) == (b"glTF",2,path.stat().st_size,0x4E4F534A)
        contents = json.loads(file.read(chunk))
    clips = {a["name"]: max(contents["accessors"][s["input"]]["max"][0] for s in a["samplers"])
             for a in contents.get("animations",[])}
    assert clips.keys() == {"Idle","Run"}, clips
    assert len(contents["skins"]) == 1
    assert len(contents["meshes"]) == 1
    primitives = contents["meshes"][0]["primitives"]
    assert all("WEIGHTS_0" in p["attributes"] for p in primitives)
    accessors = [contents["accessors"][p["attributes"]["POSITION"]] for p in primitives]
    lower = [min(a["min"][i] for a in accessors) for i in range(3)]
    upper = [max(a["max"][i] for a in accessors) for i in range(3)]
    assert abs(lower[1]) < .001 and 1.72 < upper[1] < 2.1,(lower,upper)
    triangles = sum(contents["accessors"][p["indices"]]["count"]//3 for p in primitives)
    print(f"SHADYPORT_RUNNER {path.parent.name}/{path.name} min={lower} max={upper} "
          f"triangles={triangles} bytes={length} clips={clips}",flush=True)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(path))
    scene = bpy.context.scene
    rig = next(obj for obj in scene.objects if obj.type == "ARMATURE")
    body = next(obj for obj in scene.objects if obj.type == "MESH")
    assert len(rig.data.bones) >= 20
    # Compare sampled geometry to the rest pose at multiple Run phases.
    def sample(frame):
        scene.frame_set(math.floor(frame), subframe=frame-math.floor(frame))
        obj = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
        return [obj.data.vertices[i].co.copy() for i in range(0,len(obj.data.vertices),37)]
    track = next(track for track in rig.animation_data.nla_tracks if track.name == "Run")
    for candidate in rig.animation_data.nla_tracks:
        candidate.mute = candidate != track
    rig.animation_data.action = None
    start = track.strips[0].frame_start
    end = track.strips[0].frame_end
    samples = [sample(start+(end-start)*i/4) for i in range(5)]
    changes = [max((a-b).length for a,b in zip(samples[0],phase)) for phase in samples[1:]]
    assert max(changes) > .20,changes
    assert changes[-1] < .001,changes
    print(f"SHADYPORT_RUNNER_ROUNDTRIP {path.stem} samples={changes}", flush=True)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--")+1:]
    if args[0] not in ("Rybo","Maya"):
        raise ValueError("Choose Rybo or Maya")
    render_dir = Path(args[1]).resolve(strict=True) if len(args)>1 else None
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    OUT.mkdir(parents=True,exist_ok=True)
    runner = Runner(args[0])
    runner.build()
    runner.export(render_dir)
