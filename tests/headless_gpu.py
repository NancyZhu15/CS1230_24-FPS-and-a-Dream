# optional linux check: renders the project's real shaders and exported c++ scene
# needs system egl/opengl, numpy, pillow, and a compiled export_scene executable
import ctypes as c
import json
from pathlib import Path
import subprocess
import sys
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
exporter = sys.argv[1]
out = Path(sys.argv[2]) if len(sys.argv) > 2 else root / 'tests' / 'evidence'
out.mkdir(parents=True, exist_ok=True)
W, H = 960, 720
E = c.CDLL('libEGL.so.1')

def egl(name, result, args):
    f = getattr(E, name)
    f.restype, f.argtypes = result, args
    return f

ptr, integer, uint = c.c_void_p, c.c_int, c.c_uint
getproc = egl('eglGetProcAddress', ptr, [c.c_char_p])
getdisplay = c.CFUNCTYPE(ptr,uint,ptr,c.POINTER(integer))(getproc(b'eglGetPlatformDisplayEXT'))
display = getdisplay(0x31DD, None, None)
major, minor = integer(), integer()
assert egl('eglInitialize',uint,[ptr,c.POINTER(integer),c.POINTER(integer)])(display,c.byref(major),c.byref(minor))
assert egl('eglBindAPI',uint,[uint])(0x30A2)
attrs = (integer*15)(0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3038,0,0)
config, count = ptr(), integer()
assert egl('eglChooseConfig',uint,[ptr,c.POINTER(integer),c.POINTER(ptr),integer,c.POINTER(integer)])(display,attrs,c.byref(config),1,c.byref(count)) and count.value
surface = egl('eglCreatePbufferSurface',ptr,[ptr,ptr,c.POINTER(integer)])(display,config,(integer*5)(0x3057,W,0x3056,H,0x3038))
context = egl('eglCreateContext',ptr,[ptr,ptr,ptr,c.POINTER(integer)])(display,config,None,(integer*7)(0x3098,4,0x30FB,1,0x30FD,1,0x3038))
assert surface and context
assert egl('eglMakeCurrent',uint,[ptr,ptr,ptr,ptr])(display,surface,surface,context)
G = c.CDLL('libGL.so.1')

def gl(name, result, *args):
    f = getattr(G, name)
    f.restype, f.argtypes = result, list(args)
    return f

string = gl('glGetString',c.c_char_p,uint)
print('OpenGL:',string(0x1F02).decode())
create_shader = gl('glCreateShader',uint,uint)
source = gl('glShaderSource',None,uint,integer,c.POINTER(c.c_char_p),c.POINTER(integer))
compile_shader = gl('glCompileShader',None,uint)
get_shader = gl('glGetShaderiv',None,uint,uint,c.POINTER(integer))
shader_log = gl('glGetShaderInfoLog',None,uint,integer,c.POINTER(integer),c.c_char_p)
program = gl('glCreateProgram',uint)()
for filename, kind in [('default.vert',0x8B31),('default.frag',0x8B30)]:
    shader = create_shader(kind)
    text = (root/'resources'/'shaders'/filename).read_bytes()
    src = c.c_char_p(text)
    source(shader,1,c.byref(src),None)
    compile_shader(shader)
    status=integer()
    get_shader(shader,0x8B81,c.byref(status))
    log=c.create_string_buffer(8192)
    shader_log(shader,8192,None,log)
    assert status.value,log.value.decode()
    gl('glAttachShader',None,uint,uint)(program,shader)
gl('glLinkProgram',None,uint)(program)
status=integer()
gl('glGetProgramiv',None,uint,uint,c.POINTER(integer))(program,0x8B82,c.byref(status))
log=c.create_string_buffer(8192)
gl('glGetProgramInfoLog',None,uint,integer,c.POINTER(integer),c.c_char_p)(program,8192,None,log)
assert status.value,log.value.decode()
gl('glUseProgram',None,uint)(program)
getlocation=gl('glGetUniformLocation',integer,uint,c.c_char_p)
locations={}
def loc(name):
    if name not in locations: locations[name]=getlocation(program,name.encode())
    return locations[name]
def i(name,value):gl('glUniform1i',None,integer,integer)(loc(name),int(value))
def f(name,value):gl('glUniform1f',None,integer,c.c_float)(loc(name),float(value))
def v(name,value):
    gl('glUniform'+str(len(value))+'fv',None,integer,integer,c.POINTER(c.c_float))(loc(name),1,(c.c_float*len(value))(*value))
def mat(name,value,size):
    data=np.asarray(value,dtype=np.float32).ravel(order='F')
    gl('glUniformMatrix'+str(size)+'fv',None,integer,integer,c.c_ubyte,c.POINTER(c.c_float))(loc(name),1,0,data.ctypes.data_as(c.POINTER(c.c_float)))

gen=gl('glGenTextures',None,integer,c.POINTER(uint))
textures=(uint*6)();gen(6,textures)
bindtex=gl('glBindTexture',None,uint,uint)
active=gl('glActiveTexture',None,uint)
for tid,name in zip(textures,['brick_color','pavement_color','sign_color','brick_normal','pavement_normal','flat_normal']):
    image=Image.open(root/'resources'/'textures'/(name+'.png')).convert('RGBA').transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    data=image.tobytes();bindtex(0x0DE1,tid)
    gl('glTexImage2D',None,uint,integer,integer,integer,integer,integer,uint,uint,ptr)(0x0DE1,0,0x8058,*image.size,0,0x1908,0x1401,c.cast(c.c_char_p(data),ptr))
    texparam=gl('glTexParameteri',None,uint,uint,integer)
    for pname,value in [(0x2802,0x2901),(0x2803,0x2901),(0x2801,0x2703),(0x2800,0x2601)]:texparam(0x0DE1,pname,value)
    gl('glGenerateMipmap',None,uint)(0x0DE1)
i('colorMap',0);i('normalMap',1)
vao,vbo=uint(),uint()
gl('glGenVertexArrays',None,integer,c.POINTER(uint))(1,c.byref(vao))
gl('glBindVertexArray',None,uint)(vao)
gl('glGenBuffers',None,integer,c.POINTER(uint))(1,c.byref(vbo))
gl('glBindBuffer',None,uint,uint)(0x8892,vbo)
scene_cache={}
def scene(mode,phase):
    key=(mode,phase)
    if key not in scene_cache:
        args=[exporter,mode]
        if phase is not None:args.append(str(phase))
        scene_cache[key]=json.loads(subprocess.check_output(args))
    return scene_cache[key]
vertices=np.asarray(scene('material',None)['vertices'],dtype=np.float32)
gl('glBufferData',None,uint,c.c_ssize_t,ptr,uint)(0x8892,vertices.nbytes,vertices.ctypes.data,0x88E4)
for index,size,offset in [(0,3,0),(1,3,3),(2,2,6),(3,3,8),(4,3,11)]:
    gl('glEnableVertexAttribArray',None,uint)(index)
    gl('glVertexAttribPointer',None,uint,integer,uint,c.c_ubyte,integer,ptr)(index,size,0x1406,0,56,ptr(offset*4))
gl('glEnable',None,uint)(0x0B71)
gl('glEnable',None,uint)(0x0B44)
gl('glViewport',None,integer,integer,integer,integer)(0,0,W,H)

def render(name,mode='material',phase=None,normal=True,flat=False,strength=1,time=0,vertical=False):
    d=scene(mode,phase)
    gl('glClearColor',None,c.c_float,c.c_float,c.c_float,c.c_float)(0,0,0,1)
    gl('glClear',None,uint)(0x4000|0x0100)
    mat('view',np.array(d['view']).reshape((4,4),order='F'),4)
    mat('projection',np.array(d['projection']).reshape((4,4),order='F'),4)
    v('cameraPosition',d['cameraPosition'])
    for name_,value in zip(['k_a','k_d','k_s'],d['global']):f(name_,value)
    i('normalMapping',normal);f('normalStrength',strength)
    i('lightCount',len(d['lights']))
    for index,light in enumerate(d['lights']):
        for key,value in light.items():
            name_='lights['+str(index)+'].'+key
            if isinstance(value,list):v(name_,value)
            elif key=='type':i(name_,value)
            else:f(name_,value)
    for shape in d['shapes']:
        model=np.array(shape['model']).reshape((4,4),order='F')
        mat('model',model,4)
        mat('normalMatrix',np.linalg.inv(model[:3,:3]).T,3)
        for key in ['ambient','diffuse','specular']:v(key+'Color',shape[key])
        f('shininess',shape['shininess'])
        surface=shape['surface'];i('surface',surface)
        v('textureRepeat',shape['repeat']);v('emission',shape['emission'])
        velocity=shape['velocity']
        if vertical and surface==3:velocity=[0,velocity[0] or velocity[1]]
        v('scrollOffset',[(time*x)%1 for x in velocity])
        active(0x84C0);bindtex(0x0DE1,textures[surface-1 if surface else 0])
        active(0x84C1);bindtex(0x0DE1,textures[5 if flat else 4 if surface==2 else 3])
        gl('glDrawArrays',None,uint,integer,integer)(0x0004,0,len(vertices)//14)
    data=np.zeros((H,W,4),dtype=np.uint8)
    gl('glReadPixels',None,integer,integer,integer,integer,uint,uint,ptr)(0,0,W,H,0x1908,0x1401,data.ctypes.data)
    error=gl('glGetError',uint)()
    assert error==0,hex(error)
    image=np.flipud(data[:,:,:3]).copy()
    Image.fromarray(image).save(out/(name+'.png'))
    return image

results={}
images={}
for name,kw in [
    ('normal_off',dict(normal=False)),('normal_on',dict()),
    ('normal_flat',dict(flat=True)),('normal_zero',dict(strength=0)),
    ('normal_strong',dict(strength=2)),('scroll_t0',dict()),
    ('scroll_t2_5',dict(time=2.5)),('scroll_reverse',dict(time=-2.5)),
    ('scroll_full_wrap',dict(time=10)),('scroll_vertical',dict(time=2.5,vertical=True)),
    ('city_free_camera',dict(mode='city')),
    ('path_overhead',dict(mode='overhead',phase=0.125))]:
    images[name]=render(name,**kw)
for j in range(4):images['path_'+str(j)]=render('path_'+str(j),mode='city',phase=j/4)
def diff(a,b):return np.abs(images[a].astype(float)-images[b]).astype(np.int16)
assert diff('normal_on','normal_off').mean()>0.5,'normal map must change lighting'
assert diff('normal_flat','normal_off').max()<=1,'flat normal map must match geometric normals'
assert diff('normal_zero','normal_off').max()<=1,'zero strength must match geometric normals'
assert diff('scroll_t0','scroll_t2_5').mean()>0.1,'scrolling must move the advertisement'
assert diff('scroll_t0','scroll_full_wrap').max()<=1,'repeat must wrap seamlessly'
assert diff('scroll_reverse','scroll_t2_5').mean()>0.1,'reverse must move in the other direction'
results={'shader_compile_link':'pass','gl_errors':0,'normal_on_off_mean_difference':float(diff('normal_on','normal_off').mean()),
         'flat_vs_off_max_difference':int(diff('normal_flat','normal_off').max()),
         'zero_vs_off_max_difference':int(diff('normal_zero','normal_off').max()),
         'scroll_wrap_max_difference':int(diff('scroll_t0','scroll_full_wrap').max()),
         'renderer':string(0x1F01).decode(),'capture_method':'headless EGL, original shaders, exported original C++ scene'}
(out/'gpu_results.json').write_text(json.dumps(results,indent=2))
print(json.dumps(results,indent=2))
print('saved',len(images),'rendered test images')
