import fluidgl
from tqdm import tqdm

fluidgl.Context.headless = True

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

for _ in tqdm(range(4000)):
    if fluidgl.Context.should_close():
        break
    
    solver.step()

    if not fluidgl.Context.headless:
        fluidgl.Context.update_camera()
        ray_marcher.render()