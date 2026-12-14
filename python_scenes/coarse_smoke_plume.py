import fluidgl
import openvdb as vdb
import numpy as np
from tqdm import tqdm
import os

def make_grid(arr_zyx, name, h, origin, fog=True):
    arr = np.ascontiguousarray(arr_zyx.transpose(2, 1, 0), dtype=np.float32)
    g = vdb.FloatGrid()
    g.copyFromArray(arr)
    g.name = name
    if fog:
        g.gridClass = vdb.GridClass.FOG_VOLUME
    g.transform = vdb.createLinearTransform(voxelSize=h)
    g.transform.postTranslate(origin)
    return g

fluidgl.Context.headless = False

smoke_config = fluidgl.SmokeConfig()
smoke_config.part_per_h = 1.5
smoke_config.density_multiplier = 1
smoke_config.cg_max_iter = 100
smoke_config.cg_tol = 0.01
smoke_config.num_push_appart = 1
smoke_config.flip_ratio = 0.9
smoke_config.part_radius = 1.8
smoke_config.domain_size = (200, 250, 200)
smoke_config.dt = 0.07

source = fluidgl.SphereInitializer()
source.set_radius_and_pos(20, (0, -100, 0), smoke_config.part_radius)
smoke_config.density_source = source
smoke_config.density_decrease_rate = 0.02
smoke_config.density_diffusion_factor = 4

smoke_config.vorticity_factor = 0.4
smoke_config.temperature_diffusion_factor = 0
smoke_config.divergence_factor = 30

smoke_config.open_bounds_x = (True, True)
smoke_config.open_bounds_y = (False, True)
smoke_config.open_bounds_z = (True, True)

smoke_config.load_open_gl()

solver = fluidgl.SmokeSolver(smoke_config)
ray_marcher = fluidgl.SmokeRayMarcher(solver)

for _ in tqdm(range(400)):
    if fluidgl.Context.should_close():
        break
    
    solver.step()

    if not fluidgl.Context.headless:
        fluidgl.Context.update_camera()
        ray_marcher.render()

density = solver.density
temp = solver.temperature
nx, ny, nz = density.shape
h = smoke_config.get_h()
origin = (-nx * h / 2 + h / 2, -ny * h / 2 + h / 2, -nz * h / 2 + h / 2)
grids = [make_grid(density, "density", h, origin),
         make_grid(temp, "temperature", h, origin, fog=False)]

path = os.path.join("python_scenes/vdb_out", f"smoke.vdb")
vdb.write(path, grids=grids)