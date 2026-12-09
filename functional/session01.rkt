#lang racket

;; =================================================================
;;
;; File: session01.rkt
;; Author: Pedro Pérez
;; Description: Defines functions for basic arithmetic operations,
;;              geometric calculations, and numerical comparisons.
;;
;; This file demonstrates the definition and use of functions
;; in Racket. It includes operations for calculating areas and
;; volumes, finding maximum values, computing interest, and
;; determining the number of real roots of a quadratic equation.
;;
;; =================================================================

;; -----------------------------------------------------------------
;; Basic arithmetic
;; -----------------------------------------------------------------

;; sum : Number Number -> Number
;; Returns the sum of a and b.
(define sum
  (lambda (a b)
    (+ a b)))

;; -----------------------------------------------------------------
;; Geometric calculations
;; -----------------------------------------------------------------

;; area-of-triangle : Number Number -> Number
;; Calculates the area of a triangle given its base and height.
(define area-of-triangle
  (lambda (base height)
    (/ 2 (* base height))))

;; area-circle : Number -> Number
;; Calculates the area of a circle given its radius.
;; Uses 3.14 as an approximation of pi.
(define area-circle
  (lambda (radius)
    (* 3.14 radius radius)))

;; area-of-ring : Number Number -> Number
;; Calculates the area of a ring (annulus) given its inner
;; and outer radii.
;; The result is the difference between the areas of the
;; outer and inner circles.
(define area-of-ring
  (lambda (inner outer)
    (- (area-circle outer) (area-circle inner))))

;; volumne-of-cylinder : Number Number -> Number
;; Calculates the volume of a cylinder given its radius
;; and height.
(define volumne-of-cylinder
  (lambda (radius height)
    (* (area-circle radius) height)))

;; -----------------------------------------------------------------
;; Maximum values
;; -----------------------------------------------------------------

;; max2 : Number Number -> Number
;; Returns the greater of two numbers, a and b.
;; If both values are equal, returns b.
(define max2
  (lambda (a b)
    (if (> a b) a b)))

;; max3 : Number Number Number -> Number
;; Returns the greatest of three numbers.
;; Uses max2 to compare the values recursively through
;; nested function calls.
(define max3
  (lambda (a b c)
    (max2 a (max2 b c))))

;; -----------------------------------------------------------------
;; Interest calculation
;; -----------------------------------------------------------------

;; interest : Number -> Number
;; Calculates the interest earned on an amount according
;; to the following rates:
;;
;; - 4% for amounts less than or equal to 1,000.
;; - 4.5% for amounts greater than 1,000 and less than
;;   or equal to 5,000.
;; - 5% for amounts greater than 5,000.
(define interest
  (lambda (amount)
    (cond
      ((<= amount 1000) (* amount 0.04))
      ((<= amount 5000) (* amount 0.045))
      (else (* amount 0.05)))))

;; -----------------------------------------------------------------
;; Quadratic equation
;; -----------------------------------------------------------------

;; how-many : Number Number Number -> Integer
;; Determines the number of distinct real roots of a quadratic
;; equation of the form ax^2 + bx + c = 0.
;;
;; Uses the discriminant (b^2 - 4ac) to determine the result:
;;
;; - Returns 2 if the discriminant is positive.
;; - Returns 1 if the discriminant is zero.
;; - Returns 0 if the discriminant is negative.
(define how-many
  (lambda (a b c)
    (cond
      ((> (* b b) (* 4 a c)) 2)
      ((= (* b b) (* 4 a c)) 1)
      (else 0))))

;; -----------------------------------------------------------------
