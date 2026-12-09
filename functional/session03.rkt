#lang racket

;; =================================================================
;;
;; File: session03.rkt
;; Author: Pedro Pérez
;; Description: Implements recursive functions to process nested
;;              lists containing numerical elements.
;;
;; This file demonstrates recursive processing of nested lists
;; through the following operations:
;;
;; 1. Counting all elements at every nesting level.
;; 2. Calculating the sum of all numerical elements.
;; 3. Counting all even numerical elements.
;; 4. Finding the greatest numerical element.
;;
;; The functions recursively traverse both the elements of a list
;; and any nested lists encountered during the traversal.
;;
;; =================================================================

;; -----------------------------------------------------------------
;; Test data
;; -----------------------------------------------------------------

;; test1 : List of Integers
;; Defines a simple list containing eight integer elements.
(define test1 '(1 2 3 4 5 6 7 8))

;; test2 : Nested List of Integers
;; Defines a nested list containing integer elements at
;; different levels of nesting.
(define test2 '(((6) (2 8)) 4 5 (1 7) 3))

;; -----------------------------------------------------------------
;; Deep list operations
;; -----------------------------------------------------------------

;; deep-count-elements : Nested-List -> Integer
;; Counts all elements in a nested list, regardless of their
;; level of nesting.
;;
;; The base case returns zero for an empty list.
;; If the first element is itself a list, the function counts
;; its elements recursively and adds the count of the remaining
;; elements.
;; Otherwise, it counts the first element and continues
;; processing the tail.
(define deep-count-elements
  (lambda (lst)
    (cond
      ((null? lst) 0)
      ((list? (car lst)) (+ (deep-count-elements (car lst))
                            (deep-count-elements (cdr lst))))
      (else (+ 1 (deep-count-elements (cdr lst)))))))

;; deep-sum-elements : Nested-List of Numbers -> Number
;; Calculates the sum of all numerical elements in a nested list.
;;
;; The base case returns zero for an empty list.
;; If the first element is a list, the function recursively
;; calculates the sum of that nested list and the remaining list.
;; Otherwise, it adds the first element to the sum of the tail.
(define deep-sum-elements
  (lambda (lst)
    (cond
      ((null? lst) 0)
      ((list? (car lst)) (+ (deep-sum-elements (car lst))
                            (deep-sum-elements (cdr lst))))
      (else (+ (car lst) (deep-sum-elements (cdr lst)))))))

;; deep-count-even : Nested-List of Integers -> Integer
;; Counts all even integers in a nested list, regardless of
;; their level of nesting.
;;
;; The base case returns zero for an empty list.
;; If the first element is a list, the function recursively
;; counts the even elements in both that list and the remaining
;; elements.
;; If the first element is even, it increments the count.
;; Otherwise, it continues processing the tail.
(define deep-count-even
  (lambda (lst)
    (cond
      ((null? lst) 0)
      ((list? (car lst)) (+ (deep-count-even (car lst))
                            (deep-count-even (cdr lst))))
      ((even? (car lst)) (+ 1 (deep-count-even (cdr lst))))
      (else (deep-count-even (cdr lst))))))

;; deep-greater : Nested-List of Numbers -> Number
;; Returns the greatest numerical element in a nested list.
;;
;; The base case returns zero for an empty list.
;; If the first element is a nested list, the function calculates
;; the greatest values in that list and in the remaining elements,
;; then compares both results.
;; Otherwise, it compares the first element with the greatest
;; value obtained from the tail.
(define deep-greater
  (lambda (lst)
    (cond
      ((null? lst) 0)
      ((list? (car lst))
       (let ((left (deep-greater (car lst)))
             (right (deep-greater (cdr lst))))
         (if (> left right) left right)))
      (else
       (let ((result (deep-greater (cdr lst))) (b 5) (c 3))
         (if (> (car lst) result) (car lst) result))))))

;; -----------------------------------------------------------------
;; Additional test data
;; -----------------------------------------------------------------

;; lst : Nested List
;; Defines a nested list containing pairs of symbols and integers.
(define lst '((a 1)(a 2)(b 1)(b 2)))

;; -----------------------------------------------------------------