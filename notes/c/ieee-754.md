# IEEE 754
https://en.wikipedia.org/wiki/IEEE_754
https://youtu.be/_NFaYk9R9jI
## Single-precision fp (32 bit)
All integers with <=7 dec digits, 2\^n for -149 <= n <= 127 can be represented exactly
1. significand precision: 24 bits (23 explicitly stored, leading 1 is implicit)
   precision = $\log_{10}(2^{24}) = 7.225$ decimal digits
2. exponent: 8 bits (biased by 127). stored 0 and 255 are special (0 = zero/subnormal, 255 = inf/NaN) so normal range is 1..254 -> -126..127

![](../../assets/pasted-image-20240820235701.png)

![](../../assets/pasted-image-20240820235804.png)

so min positive normal = $2^{-126}$ and min positive subnormal = $2^{-126 -23} = 2^{-149}$

### Converting decimal to binary32
https://en.wikipedia.org/wiki/Single-precision_floating-point_format#Converting_decimal_to_binary32

