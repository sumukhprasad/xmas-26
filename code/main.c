#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

// Because I have embarked on this fairly senseless pursuit of making 
// this more technically impressive each year, here we go.

// terminal rendering buffer dim
#define WIDTH 41
#define HEIGHT 25

// camera positions, Y is vertical, XZ is plane
#define CAMERA_Z 12.0
#define CAMERA_Y 3.5
#define FOCAL_LENGTH 25.0

// hz pos of light from tree center
#define LIGHT_RADIUS 5.0
#define LIGHT_HEIGHT 5.5
// ambient light
#define AMBIENT 0.1
#define ATTENUATION 0.025
#define VERTICAL_STEPS 20
#define ANGULAR_STEPS 128


/*
 * Since the Y axis is vertical, our space looks something like this:
 *
 *            +Y
 *             ^
 *             |
 *             |     * (x,y,z)
 *             |
 *             |
 *           O *----------> +X
 *            /
 *           /
 *        +Z
 * This rudimentary 3d engine can render arbitrarily complex stuff, just not 
 * particularly fast. It will suffice for this, however.
 */
typedef struct {
	double x, y, z;
} Vertex;

typedef struct {
	Vertex position;
	Vertex normal;
} VertexData;

typedef struct {
	VertexData *vertices;
	size_t vertexCount;
	size_t capacity;
} Mesh;

typedef struct {
	char character;
	double depth;
} Pixel;

typedef struct {
	Vertex position;
} Light;

Mesh treeMesh;



// vector stuff, i store the vector as a vertex for normals as it's the same number of values anyways.
// len = sqrt(V.x^2 + V.y^2 + V.z^2), V_n = { V_i/len }
Vertex normalize(Vertex v) {
	double len = sqrt(
		v.x * v.x +
		v.y * v.y +
		v.z * v.z
	);

	if (len == 0.0)
		return (Vertex){0, 0, 0};

	return (Vertex){
		v.x / len,
		v.y / len,
		v.z / len
	};
}

double dot(Vertex a, Vertex b) {
	return a.x * b.x +
		   a.y * b.y +
		   a.z * b.z;
}

// this is primarily to calculate how far away from the light we are.
Vertex subtract(Vertex a, Vertex b) {
	return (Vertex){
		a.x - b.x,
		a.y - b.y,
		a.z - b.z
	};
}

void addVertex(Vertex position, Vertex normal) {
	if (treeMesh.vertexCount >= treeMesh.capacity) {
		treeMesh.capacity = treeMesh.capacity
			? treeMesh.capacity * 2
			: 256;

		treeMesh.vertices = realloc(
			treeMesh.vertices,
			treeMesh.capacity * sizeof(VertexData)
		);

		if (!treeMesh.vertices) {
			perror("realloc failure");
			exit(EXIT_FAILURE);
		}
	}

	treeMesh.vertices[treeMesh.vertexCount++] =
		(VertexData){position, normalize(normal)};
}

/*
 * Frustum is essentially a cut-up cone.
 *
 *           r1
 *        _______........... y1
 *       /       \
 *      /         \   slope = (r0-r1)/(y1-y0)
 *     /           \
 *     -------------........ y0
 *           r0
 *
 * ... then calculate the normal and push into our mesh, interpolate radius from start to end.
 */
void addFrustum(
	double startY,
	double endY,
	double startRad,
	double endRad,
	int verticalSteps,
	int angularSteps
) {
	double dy = endY - startY;

	if (dy == 0.0 || verticalSteps <= 0 || angularSteps <= 0)
		return;

	double slope = (startRad - endRad) / dy;

	for (int i = 0; i <= verticalSteps; i++) {
		double t = (double)i / verticalSteps;

		double y = startY + t * dy;
		double r = startRad + t * (endRad - startRad);

		for (int j = 0; j < angularSteps; j++) {
			double theta = 2.0 * M_PI * j / angularSteps;

			Vertex position = {
				.x = r * cos(theta),
				.y = y,
				.z = r * sin(theta)
			};

			Vertex normal = {
				.x = cos(theta),
				.y = slope,
				.z = sin(theta)
			};

			addVertex(position, normal);
		}
	}
}

void createTree(void) {
	// trunk
	addFrustum(0.0, 1.0, 0.25, 0.25, 6, 32);
	
	// bottom third
	addFrustum(1.5, 4.5, 1.7, 0.0, VERTICAL_STEPS, ANGULAR_STEPS);

	// middle third
	addFrustum(3.0, 6.0, 1.4, 0.0, VERTICAL_STEPS, ANGULAR_STEPS);

	// top third
	addFrustum(4.8, 7.5, 1.0, 0.0, VERTICAL_STEPS, ANGULAR_STEPS);
}

/*
 * Lighting!
 * Lighting is accomplished by taking the distance vec from vertice to light source,
 * squaring it for distance^2 (inverse square law), direction etc. etc.
 */
double calculateLighting(VertexData v, Light light) {
	Vertex direction = subtract(
		light.position,
		v.position
	);

	double distanceSquared = dot(direction, direction);

	direction = normalize(direction);

	// lambert diffuse reflection, D = max(0, NdotL). ensures that surfaces
	// facing away do not receive diffuse illumination.
	double diffuse = fmax(
		0.0,
		dot(v.normal, direction)
	);

	// Attenuation is \frac{1}{1+kd^2} at point at distance d from source
	double attenuation = 1.0 / (
		1.0 + ATTENUATION * distanceSquared
	);
	// Intensity is I_a + (1-I_a)*D*A where I_a is ambient
	double intensity = AMBIENT +
		(1.0 - AMBIENT) * diffuse * attenuation;

	return fmin(1.0, fmax(0.0, intensity));
}

int project(
	Vertex v,
	int *screenX,
	int *screenY,
	double *depth
) {
	double z = CAMERA_Z - v.z;

	if (z <= 0.1)
		return 0;

	// projection for a point (x,y,z) is given by:
	// x' = (F*x)/z
	// y' = (F*y)/z
	// F is focal length.
	double px = FOCAL_LENGTH * v.x / z;
	double py = FOCAL_LENGTH * (v.y - CAMERA_Y) / z;

	// Characters are approximately twice as tall as they are wide.
	*screenX = (int)lround(WIDTH / 2.0 + 2.0 * px);
	*screenY = (int)lround(HEIGHT / 2.0 - py);

	*depth = z;

	return (
		*screenX >= 0 && *screenX < WIDTH &&
		*screenY >= 0 && *screenY < HEIGHT
	)? 1 : 0;
}

// clear everything and set to empty space at infinity
void clearBuffer(Pixel buffer[HEIGHT][WIDTH]) {
	for (int y = 0; y < HEIGHT; y++) {
		for (int x = 0; x < WIDTH; x++) {
			buffer[y][x].character = ' ';
			buffer[y][x].depth = INFINITY;
		}
	}
}

/*
 * Renderer
 * This is pretty rudimentary, we have a brightness ramp and calculate brightness for every
 * vertex in the mesh, then project it onto screen.
 * We use a depth buffer to make sure we're not accidentally rendering vertices that are
 * supposed to be obstructed.
 */
void renderTree(
	Pixel buffer[HEIGHT][WIDTH],
	Light light
) {
	const char *ramp = " .:-=+*#%@";
	const int rampLength = 10;

	for (size_t i = 0; i < treeMesh.vertexCount; i++) {
		VertexData v = treeMesh.vertices[i];

		int sx, sy;
		double depth;

		if (!project(v.position, &sx, &sy, &depth))
			continue;

		Pixel *pixel = &buffer[sy][sx];

		// Keep the closest vertex at this screen position.
		if (depth >= pixel->depth)
			continue;

		double intensity = calculateLighting(v, light);

		int index = (int)(intensity * (rampLength - 1));

		pixel->character = ramp[index];
		pixel->depth = depth;
	}
}

// done with the murky graphics stuff, now to print stuff.
void printBuffer(Pixel buffer[HEIGHT][WIDTH]) {
	// move to top left
	printf("\033[H");

	for (int y = 0; y < HEIGHT; y++) {
		for (int x = 0; x < WIDTH; x++) {
			putchar(buffer[y][x].character);
		}

		putchar('\n');
	}
	
	// force everything out NOW
	fflush(stdout);
}


void delayFrame(void) {
	struct timespec ts = {
		.tv_sec = 0,
		.tv_nsec = 50000000
	};

	nanosleep(&ts, NULL);
}

int main(void) {
	Pixel buffer[HEIGHT][WIDTH];

	createTree();

	// Use the alternate terminal screen.
	printf("\033[?1049h");
	// hide cursor
	printf("\033[?25l");
	// clear screen
	printf("\033[2J");

	double angle = 0.0;

	for (;;) {
		clearBuffer(buffer);

		// circle the light around
		Light light = {
			.position = {
				.x = LIGHT_RADIUS * cos(angle),
				.y = LIGHT_HEIGHT,
				.z = LIGHT_RADIUS * sin(angle)
			}
		};

		renderTree(buffer, light);
		printBuffer(buffer);

		angle += 0.04;

		// wrap around the angles
		if (angle >= 2.0 * M_PI)
			angle -= 2.0 * M_PI;

		delayFrame();
	}

	return 0;
}