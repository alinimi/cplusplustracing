# include <algorithm/perlin.h>


// https://userpages.cs.umbc.edu/olano/s2002c36/ch02.pdf
// https://www.researchgate.net/publication/216813608_Simplex_noise_demystified
namespace algorithm {
    Perlin::Perlin(RNG& rng) {
        for (int i = 0; i < point_count; i++) {
            randfloat[i] = rng.random_double();
        }
        Perlin::permute<point_count>(perm_x, rng);
        Perlin::permute<point_count>(perm_y, rng);
        Perlin::permute<point_count>(perm_z, rng);
    }

    const double Perlin::noise(const point3& p) const {
        constexpr double F3 = 1.0 / 3.0;
        const double s = (p.x + p.y + p.z) * F3; // Very nice and simple skew factor for 3D
        const int i = std::floor(p.x + s);
        const int j = std::floor(p.y + s);
        const int k = std::floor(p.z + s);

        constexpr double G3 = 1.0 / 6.0;
        const double t = (i + j + k) * G3;
        const vec3 P0 = vec3(i, j, k) - t; //Cell origin
        const vec3 p0 = p - P0; // Offset

        // For the 3D case, the simplex shape is a slightly irregular tetrahedron.
        // Determine which simplex we are in.
        ivec3 v1; // Offsets for second corner of simplex in (i,j,k) coords
        ivec3 v2; // Offsets for third corner of simplex in (i,j,k) coords


        int index = ((p0.x > p0.y) << 2) + ((p0.x > p0.z) << 1) + (int)(p0.y > p0.z);

        switch (index) {
        case 0:
            //z>y>x : 0+0+0=0
            v1 = { 0,0,1 };
            v2 = { 0,1,1 };
            break;
        case 1:
            //y>z>x : 0+0+1=1
            v1 = { 0,1,0 };
            v2 = { 0,1,1 };
            break;
        case 3:
            //y>x>z : 0+2+1=3
            v1 = { 0,1,0 };
            v2 = { 1,1,0 };
            break;
        case 4:
            //z>x>y : 4+0+0=4
            v1 = { 0,0,1 };
            v2 = { 1,0,1 };
            break;
        case 6:
            //x>z>y : 4+2+0=6
            v1 = { 1,0,0 };
            v2 = { 1,0,1 };
            break;
        case 7:
            //x>y>z : 4+2+1=7
            v1 = { 1,0,0 };
            v2 = { 1,1,0 };
            break;
        default:
            break;
            // assert(false && "Impossible case encountered"); TODO: enable assertion
        }
        const vec3 p1 = p0 - vec3(v1) + G3;
        const vec3 p2 = p0 - vec3(v2) + G3 * 2;
        const vec3 p3 = p0 - vec3(1., 1., 1.) + G3 * 3;


        const int ii = i & 255;
        const int jj = j & 255;
        const int kk = k & 255;


        int gi0 = (perm_x[ii] ^ perm_y[jj] ^ perm_z[kk]) % 12;
        int gi1 = (perm_x[ii + v1.x] ^ perm_y[jj + v1.y] ^ perm_z[kk + v1.z]) % 12;
        int gi2 = (perm_x[ii + v2.x] ^ perm_y[jj + v2.y] ^ perm_z[kk + v2.z]) % 12;
        int gi3 = (perm_x[ii + 1] ^ perm_y[jj + 1] ^ perm_z[kk + 1]) % 12;
        // int gi0 = 0;
        // int gi1 = 0;
        // int gi2 = 0;
        // int gi3 = 0;



        double n0, n1, n2, n3; // Noise contributions from the four corners

        double t0 = 0.6 - glm::length2(p0);

        if (t0 < 0) n0 = 0.0;
        else {
            t0 *= t0;
            n0 = t0 * t0 * glm::dot(grad3[gi0], p0);
        }
        double t1 = 0.6 - glm::length2(p1);
        if (t1 < 0) n1 = 0.0;
        else {
            t1 *= t1;
            n1 = t1 * t1 * glm::dot(grad3[gi1], p1);
        }
        double t2 = 0.6 - glm::length2(p2);
        if (t2 < 0) n2 = 0.0;
        else {
            t2 *= t2;
            n2 = t2 * t2 * glm::dot(grad3[gi2], p2);
        }
        double t3 = 0.6 - glm::length2(p3);
        if (t3 < 0) n3 = 0.0;
        else {
            t3 *= t3;
            n3 = t3 * t3 * glm::dot(grad3[gi3], p3);
        }
        return 32.0 * (n0 + n1 + n2 + n3);
        // return index/8.;
    }



    // static double trilinear_interp(double c[2][2][2], double u, double v, double w) {
    //     auto accum = 0.0;
    //     for (int i = 0; i < 2; i++)
    //         for (int j = 0; j < 2; j++)
    //             for (int k = 0; k < 2; k++)
    //                 accum += (i * u + (1 - i) * (1 - u))
    //                 * (j * v + (1 - j) * (1 - v))
    //                 * (k * w + (1 - k) * (1 - w))
    //                 * c[i][j][k];

    //     return accum;
    // }
}