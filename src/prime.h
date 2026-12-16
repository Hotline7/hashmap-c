#ifndef PRIME_H
#define PRIME_H

/* Returns 1 if x is prime, 0 if not, -1 if undefined (x < 2). */
int is_prime(const int x);

/* Returns the smallest prime >= x. */
int next_prime(int x);

#endif /* PRIME_H */
