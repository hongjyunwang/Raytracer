#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <fstream>

// Vector3 struct for 3D operations
struct Vector3 {
    float x, y, z;
    
    Vector3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    
    Vector3 operator+(const Vector3& v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
    Vector3 operator-(const Vector3& v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
    Vector3 operator*(float s) const { return Vector3(x * s, y * s, z * s); }
    Vector3 invert() const {return Vector3(-x, -y, -z);}
    float dot(const Vector3& v) const { return x * v.x + y * v.y + z * v.z; }
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    Vector3 normalize() const { 
        float len = length();
        if (len == 0) return Vector3(0, 0, 0);
        return Vector3(x/len, y/len, z/len); 
    }

    // Calculating the ideal reflection vector from the normal
    Vector3 reflect(const Vector3& normal) const {
        return *this - normal * (2.0f * this->dot(normal));
    }
};

// Material struct
struct Material {
    float diffuse;      // How much diffuse light to reflect (0-1)
    float specular;     // How much specular light to reflect (0-1)  
    float shininess;    // Specular exponent (higher = sharper highlights)
    float ior; // Index of refraction (0-1), applied in Snell's Law
    float reflectivity; // ratio of light to reflect
    float transparency; // Ratio of light (that is not reflected) to allow directly through
    
    Material(float d = 0.7f, float s = 0.3f, float sh = 50.0f, float i = 1, float rf = 0.0, float t = 0.0) : 
        diffuse(d), specular(s), shininess(sh), ior(i), reflectivity(rf), transparency(t) {}
};

// Color struct
struct Color {
    float r, g, b;
    
    Color(float r = 0, float g = 0, float b = 0) : r(r), g(g), b(b) {}
    
    Color operator*(float intensity) const {
        return Color(
            std::min(r * intensity, 255.0f),
            std::min(g * intensity, 255.0f),
            std::min(b * intensity, 255.0f)
        );
    }
    Color operator+(const Color& c) const {
        return Color(r + c.r, g + c.g, b + c.b);
    }
    
    // Convert to RGB bytes
    int getRed() const { return (int)std::max(0.0f, std::min(255.0f, r)); }
    int getGreen() const { return (int)std::max(0.0f, std::min(255.0f, g)); }
    int getBlue() const { return (int)std::max(0.0f, std::min(255.0f, b)); }
};

// Sphere struct
struct Sphere {
    Vector3 center;
    float radius;
    Color color;
    Material material;
    
    Sphere(Vector3 c, float r, Color col, Material mat = Material()) 
        : center(c), radius(r), color(col), material(mat){}
};

// Plane struct
struct Plane {
    // Infinite plane
    Vector3 point;
    Vector3 v1;
    Vector3 v2;

    Color color;
    Material material;
    float reflectivity;

    Plane(Vector3 p, Vector3 v1, Vector3 v2, Color col, Material mat = Material(), float rf = 0.0) 
        : point(p), v1(v1), v2(v2), color(col), material(mat), reflectivity(rf){}
};

// Light structures
struct AmbientLight {
    float intensity;
    AmbientLight(float i) : intensity(i) {}
};
struct PointLight {
    Vector3 position;
    float intensity;
    Color color;
    PointLight(Vector3 pos, float i, Color c = Color(255, 255, 255)) 
        : position(pos), intensity(i), color(c) {}
};
struct DirectionalLight {
    Vector3 direction;
    float intensity;
    Color color;
    DirectionalLight(Vector3 dir, float i, Color c = Color(255, 255, 255)) 
        : direction(dir), intensity(i), color(c) {}
};

// Scene configuration
class Scene {
public:
    std::vector<Sphere> spheres;
    std::vector<AmbientLight> ambientLights;
    std::vector<PointLight> pointLights;
    std::vector<DirectionalLight> directionalLights;
    
    Scene() {
        // CREATE DIFFERENT MATERIALS
        Material shiny(0.6f, 0.8f, 100.0f, 1.0f, 0.0f, 0.0f);     // Very shiny (like metal)
        Material medium(0.7f, 0.4f, 50.0f, 1.0f, 0.5f, 0.0f);     // Medium shine (like plastic)
        Material matte(0.9f, 0.1f, 10.0f, 1.0f, 0.0f, 0.0f);      // Almost matte (like chalk)
        Material ground(0.8f, 0.2f, 5.0f, 1.0f, 0.0f, 0.0f);      // Slightly reflective ground
        Material transparent(0.1f, 0.9f, 150.0f, 2.0f, 0.2f, 0.9f); // Transparent with refraction
        
        spheres.push_back(Sphere(Vector3(0, 0, 30), 2, Color(255, 50, 50), matte)); // Red sphere       
        spheres.push_back(Sphere(Vector3(3, -1, 28), 1.5, Color(41, 22, 261), shiny)); // Blue sphere  
        spheres.push_back(Sphere(Vector3(-3, -1, 32), 3, Color(50, 255, 50), matte)); // Green sphere
        
        // Ground and wall spheres
        spheres.push_back(Sphere(Vector3(0, -6005, 20), 6000, Color(200, 200, 200), ground));
        spheres.push_back(Sphere(Vector3(0, 0, 6050), 6000, Color(200, 200, 200), ground));  

        // spheres.push_back(Sphere(Vector3(4, 4, 31), 4, Color(4, 4, 11), shiny, 0.9));
        // spheres.push_back(Sphere(Vector3(-2, 2, 31), 1.5, Color(935, 225, 243), shiny, 0.1));

        // Spheres for canvas correction
        // spheres.push_back(Sphere(Vector3(0, 0, 25), 3, Color(255, 255, 255), shiny, 0.0));
        // spheres.push_back(Sphere(Vector3(8, 8, 25), 3, Color(255, 255, 255), shiny, 0.0));

        // Transparent Sphere
        spheres.push_back(Sphere(Vector3(1.5, 1.5, 25), 2, Color(255, 255, 255), transparent));
        
        ambientLights.push_back(AmbientLight(0.2f));
        pointLights.push_back(PointLight(Vector3(5, 3, 3), 0.8f, Color(255, 255, 255)));
        directionalLights.push_back(DirectionalLight(Vector3(25, 25, 25), 0.3f));
    }
};

// Ray Tracer class
class RayTracer {
private:
    Scene scene;
    Vector3 viewport;
    Color backgroundColor;
    
public:
    RayTracer() : viewport(1, 1, 1), backgroundColor(30, 30, 50) {} // Dark blue background

    Color computeLighting(const Vector3& P, const Vector3& N, const Vector3& V, const Material& material, const Color& baseColor) {
        /**
         * Inputs:
         * - P: The current point we are computing lighting for
         * - N: The normal vector of the surface P lies on
         * - V: view direction, which is the direction from the surface point P toward the camera/viewer. Used for specular reflection
         */
        Color totalColor(0, 0, 0);
        
        // Ambient lighting
        for (const auto& light : scene.ambientLights) {
            Color ambient = baseColor * (light.intensity * material.diffuse);
            totalColor = totalColor + ambient;
        }
        
        // Point lights
        for (const auto& light : scene.pointLights) {
            Vector3 L = (light.position - P).normalize();
            float distanceToLight = (light.position - P).length();

            // Handle shadows
            if (determineShadow(P, L, distanceToLight)){ // tMax = distanceToLight so the tracing stops at point light
                continue;
            }
 
            // Diffuse component
            float n_dot_l = std::max(0.0f, N.dot(L));
            if (n_dot_l > 0) {
                Color diffuse = baseColor * (light.intensity * material.diffuse * n_dot_l);
                totalColor = totalColor + diffuse;
            }
            
            // Specular component with Phong Reflection Model
            if (n_dot_l > 0 && material.specular > 0) {
                Vector3 R = (L * -1.0f).reflect(N);  // R = Ideal reflect light direction
                float r_dot_v = std::max(0.0f, R.dot(V)); // V = View direction
                
                if (r_dot_v > 0) {
                    float specular_intensity = std::pow(r_dot_v, material.shininess);
                    Color specular = light.color * (light.intensity * material.specular * specular_intensity);
                    totalColor = totalColor + specular;
                }
            }
        }
        
        // Directional lights
        for (const auto& light : scene.directionalLights) {
            Vector3 L = light.direction.normalize() * -1.0f;

            // Handle shadows
            if (determineShadow(P, L, INFINITY)){
                continue;
            }
            
            // Diffuse Component
            float n_dot_l = std::max(0.0f, N.dot(L));
            if (n_dot_l > 0) {
                Color diffuse = baseColor * (light.intensity * material.diffuse * n_dot_l);
                totalColor = totalColor + diffuse;
            }
            
            // Specular component
            if (n_dot_l > 0 && material.specular > 0) {
                Vector3 R = (L * -1.0f).reflect(N);
                float r_dot_v = std::max(0.0f, R.dot(V));
                
                if (r_dot_v > 0) {
                    float specular_intensity = std::pow(r_dot_v, material.shininess);
                    Color specular = light.color * (light.intensity * material.specular * specular_intensity);
                    totalColor = totalColor + specular;
                }
            }
        }
        
        return totalColor;
    }

    bool determineShadow(const Vector3& P, const Vector3& L, float maxDistance) {
        // Offset ray origin slightly to avoid self-intersection
        const float EPSILON = 0.001f;
        Vector3 shadowRayOrigin = P + L * EPSILON;
        
        auto [blockingSphere, blockingT] = findSphereIntersection(shadowRayOrigin, L, EPSILON, maxDistance);
        
        // No intersection found
        if (blockingSphere == nullptr) {
            return false;
        }
        // Something is blocking the light
        return true;
    }
    
    Vector3 applySnell(const Vector3& I, const Vector3& N, float n1, float n2) {
        /**
         * Simple refraction calculation
         * I: incident direction (normalized)
         * N: surface normal (normalized) 
         * n1: IOR of medium we're leaving
         * n2: IOR of medium we're entering
         */
        float n = n1 / n2;
        
        Vector3 T = N * ((n * I.dot(N)) - sqrt(1 - (pow(n, 2)) * (1 - pow(I.dot(N), 2)))) - (I * n);

        return T.normalize();
    }

    Color traceRay(const Vector3& origin, const Vector3& direction, float tMin, float tMax, int recurMax) {
        /**
         * This function traces (shoots) a ray for a given pixel on the canvas.     
         * The ray goes through each sphere in the scene and compute the closest  
         * point of intersection for each sphere.
         * 
         * Now implements recursive ray tracing
         * 
         * Inputs:
         * - origin: [0, 0, 0]
         * - direction: [a, b, c] representing the direction the ray shoots
         * - tMin: Minimum "distance" from the sphere we can see
         * - tMax: Maximum "distance" from the sphere we can see
         * 
         * Outputs:
         * - Color of the closest sphere the ray intersects, which will be 
         * the color we paint the canvas pixel
        */
        
        // closestSphere is the hit sphere object
        // closestT is the parameter t that allows the ray to hit the sphere
        auto [closestSphere, closestT] = findSphereIntersection(origin, direction, tMin, tMax);
        
        if (closestSphere == nullptr) {
            return backgroundColor;
        }
        
        // Compute intersection point and normal
        Vector3 P = origin + direction * closestT; // Intersection point
        Vector3 N = (P - closestSphere->center).normalize(); // Normal unit vector
        Vector3 V = (origin - P).normalize(); // Unit vector that points from the intersection point to the origin

        Color local_color = computeLighting(P, N, V, closestSphere->material, closestSphere->color);

        // Handle Refraction
        Vector3 T = direction;
        float ior = closestSphere->material.ior;
        if (ior != 1.0f && recurMax > 0) {
            const float EPSILON = 0.001f;
            
            // Calculate T
            Vector3 T = applySnell(direction, N, 1.0f, ior); // T
            Vector3 entryPoint = P + T * EPSILON;
            
            // Find where ray exits sphere
            // auto [exitSphere, exitT] = findSphereIntersection(entryPoint, T, EPSILON, INFINITY);
            // Vector3 exitPoint = entryPoint + T * exitT;
            
            // return traceRay(exitPoint, T, EPSILON, INFINITY, recurMax - 1);
        }

        // Handle reflection and transparency
        float r = closestSphere->material.reflectivity;
        float t = closestSphere->material.transparency;
        // Base Cases: reached recursion depth or surface not reflective
        if (recurMax <= 0 || r <= 0) {
            // Condition on the recursion
            if (t != 0.0){
                const float EPSILON = 0.001f;
            Vector3 offsetOrigin = P + direction * EPSILON;
            return local_color * (1 - t) + traceRay(offsetOrigin, T, EPSILON, tMax, recurMax) * t; // FIX Direction when implementing refraction
            }
            return local_color;
        }
        // Recursive Case: perform specular reflection with inverted incoming ray
        Vector3 reflectedRay = direction.reflect(N);
        Color reflected_color = traceRay(P, reflectedRay, tMin, tMax, recurMax - 1);
        
        // Condition on the recursion
        if (t != 0.0){
            const float EPSILON = 0.001f;
            Vector3 offsetOrigin = P + direction * EPSILON;
            return (local_color * (1 - t) + traceRay(offsetOrigin, T, EPSILON, tMax, recurMax) * t) * (1 - r) + reflected_color * r; // FIX Direction when implementing refraction
        }
        return (local_color * (1 - r)) + reflected_color * r;
    }


    // ================= Mathematical Intersection Functions =================

    std::pair<float, float> intersectRaySphere(const Vector3& origin, const Vector3& direction, const Sphere& sphere) {
        /**
        * Calculates the intersection between a ray and a sphere. Note
        * that the return value is not the point(s) of intersection but rather
        * the parameter t that allows for intersection given the direction and 
        * the sphere
        * 
        * Inputs:
        * - Origin: [0, 0, 0]
        * - direction: [a, b, c], the direction of the ray
        * - sphere: the sphere we are calculating intersection(s) for
        * 
        * Outputs:
        * - [t1, t2], the parameter of a ray's two potential intersection points with
        * the gi
        */
        float r = sphere.radius;
        Vector3 CO = origin - sphere.center;
        
        float a = direction.dot(direction);
        float b = 2.0f * CO.dot(direction);
        float c = CO.dot(CO) - r * r;
        
        float discriminant = b * b - 4 * a * c;
        
        if (discriminant < 0) {
            return std::make_pair(INFINITY, INFINITY);
        }
        
        float t1 = (-b + std::sqrt(discriminant)) / (2 * a);
        float t2 = (-b - std::sqrt(discriminant)) / (2 * a);
        
        return std::make_pair(t1, t2);
    }

    std::pair<Sphere*, float> findSphereIntersection(const Vector3& origin, const Vector3& direction, float tMin, float tMax) {
        float closestT = INFINITY;
        Sphere* closestSphere = nullptr;
        
        for (auto& sphere : scene.spheres) {
            auto [t1, t2] = intersectRaySphere(origin, direction, sphere);
            
            if (t1 >= tMin && t1 <= tMax && t1 < closestT) {
                closestT = t1;
                closestSphere = &sphere;
            }
            
            if (t2 >= tMin && t2 <= tMax && t2 < closestT) {
                closestT = t2;
                closestSphere = &sphere;
            }
        }
        
        return std::make_pair(closestSphere, closestT);
    }
    
    std::pair<Plane*, float> findPlaneIntersection(const Vector3& origin, const Vector3& direction, float tMin, float tMax) {
        
    }


    void render(std::vector<Color>& pixels, int width=800, int height=800) {
        /**
         * Main rendering process
        */
        Vector3 origin(0, 0, 0);
        pixels.resize(width * height); // create long enough vector
        
        const float canvasDistance = 1.0f; // Fixed z coordinate for canvas
        
        std::cout << "Rendering " << width << "x" << height << " image...\n";
        
        // Iterate through the canvas
        for (int y = 0; y < height; y++) {
            // Progress indicator
            if (y % (height / 10) == 0) {
                std::cout << "Progress: " << (y * 100 / height) << "%\n";
            }
            
            for (int x = 0; x < width; x++) {
                // Convert pixel coordinates (-400 to 400 in pixel plane) to world coordinates (-1 to +1 in the XY plane)
                float aspectRatio = (float)width / height;
                float fov = 45.0f; 
                float scale = tan(fov * 0.5 * M_PI / 180.0f);

                // With fov = 45°: scale = tan(22.5°) ≈ 0.414
                // Meaning the canvas now spans -0.414 to +0.414 at z=1
                // Meaning less elliptical projections

                float screenX = (x - width/2.0f) * scale * aspectRatio / (width/2.0f);
                float screenY = (height/2.0f - y) * scale / (height/2.0f);

                // Ray direction from origin to pixel on canvas at z=1
                Vector3 direction(screenX - 0, screenY - 0, canvasDistance - 0);
                direction = direction.normalize();
                Color color = traceRay(origin, direction, 1.0f, INFINITY, 50);
                
                pixels[y * width + x] = color;
            }
        }
        std::cout << "Progress: 100%\n";
    }
};



// ================= High Level Processing Routine =================
void savePPM(const std::vector<Color>& pixels, int width, int height, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return;
    }
    
    // PPM header
    file << "P3\n";
    file << width << " " << height << "\n";
    file << "255\n";
    
    // Pixel data
    for (const auto& pixel : pixels) {
        file << pixel.getRed() << " " << pixel.getGreen() << " " << pixel.getBlue() << "\n";
    }
    
    file.close();
    std::cout << "Image saved as " << filename << std::endl;
}

void printASCIIPreview(const std::vector<Color>& pixels, int width, int height) {
    std::cout << "\nASCII Preview (downsized):\n";
    const int previewWidth = 60;
    const int previewHeight = 30;
    
    for (int y = 0; y < previewHeight; y++) {
        for (int x = 0; x < previewWidth; x++) {
            // Sample from the original image
            int origX = (x * width) / previewWidth;
            int origY = (y * height) / previewHeight;
            
            Color pixel = pixels[origY * width + origX];
            float brightness = (pixel.r + pixel.g + pixel.b) / (3.0f * 255.0f);
            
            // Convert brightness to ASCII character
            if (brightness > 0.8f) std::cout << '@';
            else if (brightness > 0.6f) std::cout << '#';
            else if (brightness > 0.4f) std::cout << '*';
            else if (brightness > 0.2f) std::cout << '.';
            else std::cout << ' ';
        }
        std::cout << '\n';
    }
}

int main() {
    std::cout << "=== C++ Ray Tracer ===" << std::endl;
    
    const int RENDER_WIDTH = 800;
    const int RENDER_HEIGHT = 800;
    
    RayTracer rayTracer;
    std::vector<Color> pixels;
    
    // Measure rendering time
    auto start = std::chrono::high_resolution_clock::now();
    rayTracer.render(pixels, RENDER_WIDTH, RENDER_HEIGHT);
    auto end = std::chrono::high_resolution_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "\nRay tracing completed in " << duration.count() << "ms" << std::endl;
    
    // Save image as PPM file (can be opened in most image viewers)
    savePPM(pixels, RENDER_WIDTH, RENDER_HEIGHT, "raytraced_scene.ppm");
    
    // Show ASCII preview in terminal
    printASCIIPreview(pixels, RENDER_WIDTH, RENDER_HEIGHT);
    
    std::cout << "\nDone! Open 'raytraced_scene.ppm' with any image viewer to see the full result.\n";
    std::cout << "On Mac, you can run: open raytraced_scene.ppm\n";
    
    return 0;
}