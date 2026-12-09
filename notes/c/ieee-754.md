# IEEE 754

- [Wikipedia: IEEE 754](https://en.wikipedia.org/wiki/IEEE_754)
- [Video explanation](https://youtu.be/_NFaYk9R9jI)

## Single precision (`float`, 32 bit)

Layout: 1 sign bit, 8 exponent bits, 23 fraction bits.

1. **Significand**: 24 bits of precision (23 stored, the leading 1 is implicit for normal numbers). That is $\log_{10}(2^{24}) \approx 7.22$ decimal digits.
2. **Exponent**: stored with a bias of 127. Stored values 1..254 give exponents -126..127. Stored 0 means zero or subnormal; stored 255 means infinity or NaN.

![](../../assets/pasted-image-20240820235701.png)

![](../../assets/pasted-image-20240820235804.png)

So the smallest positive normal is $2^{-126}$ and the smallest positive subnormal is $2^{-126-23} = 2^{-149}$.

Exactly representable:
- every integer with magnitude up to $2^{24} = 16\,777\,216$ (so every integer with at most 7 decimal digits);
- $2^n$ for $-149 \le n \le 127$.

### Converting decimal to binary32

[Worked steps on Wikipedia](https://en.wikipedia.org/wiki/Single-precision_floating-point_format#Converting_decimal_to_binary32)
