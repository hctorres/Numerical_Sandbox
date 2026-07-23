In the next phase I am thinking about moving to a higher level abstratcton to do some of the work that is raw code in the example 0_grid_with_field. The case and domain code in this repo are old outdated first attempts at doing something like this. 

I want to have a helper or orchistrator to define a closed geometry and automatically populate boundries for that geometry. Then I could go though a apply boundry conditions to each boundy in the geometry. 

Then we would pick what kind of grid or mesh we want to apply to the geometry. Uniform cartesian, unstructured, etc.

Then define fields on that grid or mesh.

Then finally we will do operations on those fields in our user program, like differentiate. 

I will probably start off with 1D line with 2 boundries, one on ether end, periodic boundary conditons, with a uniform gird. But the design should be extendable to be able to handle 2D rectanges with 4 boundries, periodic, derchlet or neumann boundary conditions, and uniform or non uniform grids. And so on to 3D prisms, cylinders, and spheres.