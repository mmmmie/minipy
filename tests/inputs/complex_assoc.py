# Arithmetic operations
a = 2 + 3 * 4
print("a =", a)

b = (2 + 3) * 4
print("b =", b)

c = 2 ** 3 ** 2
print("c =", c)

d = 10 / 5 - 3 + 1
print("d =", d)

e = 17 % 5
print("e =", e)

# Comparison operations
f = 5 == 5
print("f =", f)

g = 5 != 3
print("g =", g)

h = 4 <= 4
print("h =", h)

i = 6 > 2
print("i =", i)

j = (2 + 3) * 4 >= 20
print("j =", j)

# Logical operations
k = True and False
print("k =", k)

l = False or True
print("l =", l)

m = not True
print("m =", m)

n = not 1 + 2 == 3
print("n =", n)

# Bitwise operations
o = 4 & 2
print("o =", o)

p = 4 | 1
print("p =", p)

q = 5 ^ 3
print("q =", q)

r = ~5
print("r =", r)

s = 1 << 3
print("s =", s)

t = 16 >> 2
print("t =", t)

# Mixed operations
u = 3 + 2 * 4 & 7
print("u =", u)

v = 1 | 2 ^ 3 & 4
print("v =", v)

w = (5 + 3) << 2
print("w =", w)

x = ~1 + 2
print("x =", x)

y = not 1 & 0
print("y =", y)

z = 2 ** 3 + 1 << 2
print("z =", z)

# Combined logic + comparison + bitwise + arithmetic
aa = (5 + 3 * 2) == 11 and (4 | 1) < 10
print(type(aa))
print(aa)
print("aa =", aa)

ab = not (4 & 1 == 0) or 5 > 3
print("ab =", ab)

ac = 1 << 2 + 3 >> 1
print("ac =", ac)

