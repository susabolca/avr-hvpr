#ifndef BITS_H
#define BITS_H

struct tag_bit_field_8_t
{
        unsigned char b0 :1;
        unsigned char b1 :1;
        unsigned char b2 :1;
        unsigned char b3 :1;
        unsigned char b4 :1;
        unsigned char b5 :1;
        unsigned char b6 :1;
        unsigned char b7 :1;
};

struct tag_bit_field_16_t
{
        unsigned char b0  :1;
        unsigned char b1  :1;
        unsigned char b2  :1;
        unsigned char b3  :1;
        unsigned char b4  :1;
        unsigned char b5  :1;
        unsigned char b6  :1;
        unsigned char b7  :1;
        unsigned char b8  :1;
        unsigned char b9  :1;
        unsigned char b10 :1;
        unsigned char b11 :1;
        unsigned char b12 :1;
        unsigned char b13 :1;
        unsigned char b14 :1;
        unsigned char b15 :1;
};


#define BIT8(reg) 		(*((volatile  struct tag_bit_field_8_t *) (&reg)))
#define BIT16(reg) 	(*((volatile  struct tag_bit_field_16_t *) (&reg)))




#endif // BITS_H
