import unittest

from tools.validate_course import check_points, validate


class ValidationTests(unittest.TestCase):
    def test_course(self):
        self.assertEqual(len(validate()), 18)

    def test_order_and_membership(self):
        route = [(0, -.001), (0, 0)]
        ring = [(-.0001, -.0001), (-.0001, .0001), (.0001, .0001), (.0001, -.0001)]
        points = [(0, -.0001), (0, 0), (0, .0001)]
        with self.assertRaisesRegex(ValueError, "order"):
            check_points(points[::-1], route, ring)
        with self.assertRaisesRegex(ValueError, "outside"):
            check_points([(.001, lon) for _, lon in points], route, ring)
