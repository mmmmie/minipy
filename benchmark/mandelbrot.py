# Mandelbrot adapted to an ascii version
# Since plotting isn't possible with the interpreter design

def main():
    width = 200
    height = 200
    max_iter = 100

    y = 0
    while y < height:
        x = 0
        line = ""
        while x < width:
            re = 3.5 * x / width - 2.5
            im = 2.0 * y / height - 1.0
            cr = re
            ci = im
            zr = 0.0
            zi = 0.0
            n = 0

            while (zr * zr + zi * zi <= 4.0) and (n < max_iter):
                temp = zr * zr - zi * zi + cr
                zi = 2.0 * zr * zi + ci
                zr = temp
                n = n + 1

            chars = " .:-=+*#%@"
            index = n * 10 // max_iter
            if index >= 10:
                index = 9
            line = line + chars[index]
            x = x + 1
        print(line)
        y = y + 1

main()

