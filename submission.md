## Project 6: Final Project Gear Up

The project handout can be found [here](https://cs1230.graphics/projects/final/gear-up).

### Test Cases

Insert your test cases here. Be sure to include images/videos as needed!

Camera Paths:
The camera path can be started, paused, and resumed by pressing the P key, and it can be restarted and reloaded by pressing the R key. 
Here is a video of the camera path loop (spaceship_earth_path.txt) for the scene spaceship_earth.json. This path uses quintic splines which keep position, velocity, and acceleration continuous allowing for smooth turns.


Here is the same path using cubic splines instead which is less smooth. 


If a scene does not have a corresponding path file, a default path is used which is shown here. 


L-Systems: 
The G key can be used to turn on and off L-systems, showing and removing the plants from view. 
Here is a scene containing each type of plant. The types of plants from left to right are branching trees, a palm tree, shrubs, and topiaries. Plants can be created with or without fruit or flowers by setting the "fruit" field in the scene file. Branching trees can have oranges, and shrubs and topiaries can have flowers.  

For L-systems, different numbers of iterations can be inputted in the "iterations" field in the scene file which cause different levels of detail within the plant. A higher number of iterations cause a higher level of detail as more branches are created as the symbols in the L-system are rewritten again. Here is a tree with iterations set from 1 to 5 from left to right. 

Seeds are used for plants which allow for unique plants to be created with randomness that is reproducible. The two plants on the left are identical as they use the same seed. However, the two other plants to the right use two different seeds and are different from the others. 

Instanced Rendering:
The I key can be used to turn on and off instanced rendering. 
With 96,590 objects in the scene, ipinstanced rendering reduces the number of draw calls from 96,590 to 7 calls. From this data, it is shown to also reduce the CPU time per frame from 198.4ms to 0.15ms and increase the frame rate from 5 FPS to 60 FPS. However, the frame rate is capped at 60 FPS and the FPS speedup is actually even greater. 

With Instanced Rendering:
FPS 60 | 96590 objects, 7 draw calls/frame, 0.145423 ms CPU/frame [instanced]

Without Instanced Rendering:
FPS 5 | 96590 objects, 96590 draw calls/frame, 198.422 ms CPU/frame [one by one]

As shown in these videos, without instanced rendering, the camera path is choppy, but with instanced rendering, the camera path is smooth. 

### Design Choices
For project 6, I chose to implement camera paths, L-systems, and instanced rendering. I also implemented normal mapping for extra credit. While implementing these features, I made many design choices. To start, camera paths were created using a closed loop of keyframes joined by quintic Bézier segments in order for position, velocity, and acceleration to be continuous and smooth. The velocity is steady as the velocity of keyframes are averaged from neighboring segments and are weighted by the segment's duration even if the keyframes are not perfectly spaced apart. The orientations were quaternions interpolated using de Casteljau to keep the rotation smooth and avoid warping from directly interpolating angles. The path is determined using a file ending in _path.txt which goes with a scene file and contains position, spline type, and speed data, and a function called loadFile() is used to parse and gather the data from this file. Another feature I implemented was L-systems which was used to create all of the trees, shrubs, and topiaries in the scene. The L-systems are stochastic using weighted production rules and seed generation to create a variety of unique plants. A 3D turtle is used to interpret symbols for the different features of the plants. To avoid making several objects when unnecessary, repeating segments are merged into a cylinder. The plants are made out of the existing primitive shapes, and there are a few available plant species including regular branching trees, palm trees, and shrubs as well as a plant made into a sphere which is used to make the two flower topiaries as well as the butterfly topiary. Trees can have oranges added, shrubs can have flowers added, and topiaries can have flowers added. To make the butterfly topiary, I scaled the spheres and stacked them. The scene file is able to customize most aspects of the available forms of plants. For this project, I created the entire scene, and since it has many objects, instanced rendering helped make movement within the scene smoother by reducing draw calls. For instanced rendering, objects are grouped by shape and level of detail. Each of the groups have a single draw call. For each object, its model matrix, normal matrix, and material are stored within a buffer read for the instance with its attributes. The buffer is rebuilt only when the scene or detail changes. Instanced rendering can be turned off and on using the I key and the FPS and draw calls are printed within the application output showing the improvement when using instanced rendering. Lastly, the code is organized separated into files such as files for shapes (geodesicsphere.cpp, lagoon.cpp), normalmap.cpp, and camerapath.cpp. Since I made these new shapes (geodesic sphere and lagoon), I made them into their own primitive type. 

### Collaboration/References
Resources from Final Project Features List:
https://publications.scss.tcd.ie/tech-reports/reports.94/TCD-CS-94-18.pdf
https://algorithmicbotany.org/papers/#abop
https://learnopengl.com/Advanced-OpenGL/Instancing
https://ogldev.org/www/tutorial26/tutorial26.html
https://www.opengl-tutorial.org/intermediate-tutorials/tutorial-13-normal-mapping/
// For water normal mapping
https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models

### Known Bugs
None

### Extra Credit
For extra credit, I chose to implement normal mapping to enhance elements of the scene for the different surfaces that use normal mapping which include the geodesic sphere, the lagoon, and the concrete ground. For the geodesic sphere, normal mapping is used to add grooves and bolts to add detail to the triangular panel. This texture is transformed by a per-vertex tangent frame. For the concrete flooring, a tiling normal map is generated at the start of the program and is used to make the ground look like slabs of concrete by adding an effect around the seams. This causes the seams to look deep and the concrete to look raised creating a more realistic 3D effect. Lastly, for the lagoon, a ripple normal map creates a rippling effect which affects specular lighting while the blue color stays the same. Two layers scroll across the water over time and they are built from the sum of sine waves adding a more realistic water effect. The normal map is mipmapped so the further portions of the lagoon use smaller versions of the texture allowing the ripples to fade smoothly. 
Normal mapping can be turned on and off using the N key. 
Geodesic Sphere Normal Mapping Detail: 
Here is a picture with normal mapping on the geodesic sphere. 

Here is a picture without normal mapping on the geodesic sphere. 

Concrete Seam Normal Mapping Detail:
Here is a picture with normal mapping on the concrete ground. 

Here is a picture without normal mapping on the concrete ground. 

Lagoon Normal Mapping Ripple Detail: 
Here is a video with normal mapping on the lagoon (scrolling normal map).

Here is a picture without normal mapping detail on the lagoon (still normal map). 
