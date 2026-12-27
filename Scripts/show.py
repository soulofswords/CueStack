"""Demo patch and ArtDMX frames shared by the editor and console simulator."""
import math
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path

def read_mode(path, mode):
    with zipfile.ZipFile(path) as archive:
        if archive.getinfo("description.xml").file_size > 8000000:
            raise ValueError("Description too large")
        root = ET.fromstring(archive.read("description.xml"))
    channels = next((m.find("DMXChannels") for m in root.iter("DMXMode") if m.get("Name")==mode),None)
    if channels is None:
        raise ValueError("Unknown DMX mode")
    patch = {}
    for channel in channels.findall("DMXChannel"):
        if channel.get("DMXBreak","1")!="1" or len(channel.findall("LogicalChannel"))!=1:
            raise ValueError("Only one break and one attribute per channel are supported")
        attr = channel.find("LogicalChannel").get("Attribute")
        prop = {"ColorAdd_R":"Red","ColorAdd_G":"Green","ColorAdd_B":"Blue",
                "ColorAdd_W":"White","Shutter1":"Shutter"}.get(attr,attr).lower()
        offsets = list(map(int,channel.get("Offset").split(",")))
        if prop not in ("red","green","blue","white","shutter","dimmer","pan","tilt","zoom") or len(offsets)>2:
            raise ValueError(attr)
        if (prop+"_channel" in patch or len(set(offsets))!=len(offsets) or
            any(o<1 or o>512 or o in patch.values() for o in offsets) or
            (len(offsets)>1 and prop not in ("pan","tilt"))):
            raise ValueError("Unsupported or duplicate channel offset")
        patch[prop+"_channel"] = offsets[0]
        if len(offsets)==2:
            patch[prop+"_fine_channel"] = offsets[1]
    return patch

PATCH = read_mode(Path(__file__).with_name("Studio11.gdtf"),"Studio")
RIG = [((col-3.5)*235,y,z) for y,z in [(-420,780),(180,850),(730,760)] for col in range(8)]
LOOKS = [
    ("Blue hour","225aff","00dfff",0.8,45),
    ("House of gold","ff640a","ffcc72",0.15,85),
    ("Crossfire","ff0755","125aff",-0.75,20),
    ("Orchid","b30aff","ff4880",1.45,34),
    ("Undertow","00ffc2","004aff",-0.22,12),
    ("Finale","ff9a46","d0edff",0.55,50)]
def frame(k):
    _,a,b,spread,zoom = LOOKS[k]
    result = [0]*512
    for i,(x,y,z) in enumerate(RIG):
        row,col = divmod(i,8)
        dx = x*(spread-1) + (180 if col%2 else -180)*(k%2)
        dy = (-220+row*175 if k!=4 else -480)-y
        pan = math.degrees(math.atan2(dy,dx))
        tilt = math.degrees(math.atan2(75-z,math.hypot(dx,dy)))
        rgb = bytes.fromhex(a if (row+col//2)%2 else b)
        values = [125 if k==0 else 240,255,*rgb,0]
        for angle,limit in [(pan,270),(tilt,135)]:
            values.extend(divmod(round((angle/limit+1)*32767.5),256))
        values.append(zoom)
        result[i*11:i*11+11] = values
    return result
CUE_STACK = [(k+1,look[0],0,1.8,frame(k)) for k,look in enumerate(LOOKS)]
