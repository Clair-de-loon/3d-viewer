import math

def create_grid_obj(filename, target_vertices):
    side = int(math.isqrt(target_vertices))
    actual_vertices = side * side
    faces = (side - 1) * (side - 1)

    with open(filename, 'w') as f:
        f.write(f"# Vertices: {actual_vertices}\n")

        buf = []

        for y in range(side):
            for x in range(side):
                z = math.sin(x * 0.1) * math.cos(y * 0.1)
                buf.append(f"v {x * 0.01:.4f} {y * 0.01:.4f} {z * 0.1:.4f}\n")
                if len(buf) >= 10000:
                    f.write(''.join(buf))
                    buf.clear()
        f.write(''.join(buf))
        buf.clear()

        for y in range(side - 1):
            for x in range(side - 1):
                v1 = y * side + x + 1
                v2 = v1 + 1
                v3 = (y + 1) * side + x + 2
                v4 = (y + 1) * side + x + 1
                buf.append(f"f {v1} {v2} {v3} {v4}\n")
                if len(buf) >= 10000:
                    f.write(''.join(buf))
                    buf.clear()
        f.write(''.join(buf))

    print(f"{filename} ready")


for count in (10000, 100000, 1000000):
    create_grid_obj(f"test_{count}.obj", count)