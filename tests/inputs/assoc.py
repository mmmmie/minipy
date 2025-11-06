print(2**3**2)
print(-2**2)
print(1 + 3 * 4)
print("Exponentiation (right-associative):")
print("2 ** 3 ** 2 =", 2 ** 3 ** 2)           # Should be 2 ** (3 ** 2) = 512
print("(2 ** 3) ** 2 =", (2 ** 3) ** 2)       # Should be (8) ** 2 = 64

print("Unary minus vs exponentiation:")
print("-2 ** 2 =", -2 ** 2)                   # Should be -(2 ** 2) = -4
print("(-2) ** 2 =", (-2) ** 2)               # Should be 4

print("Addition/Subtraction (left-associative):")
print("10 - 3 - 2 =", 10 - 3 - 2)             # (10 - 3) - 2 = 5
print("10 / 2 / 2 =", 10 / 2 / 2)             # (10 / 2) / 2 = 2.5

print("Mixed precedence:")
print("2 + 3 * 4 =", 2 + 3 * 4)               # 2 + (3 * 4) = 14
print("(2 + 3) * 4 =", (2 + 3) * 4)           # 5 * 4 = 20

