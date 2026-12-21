"""Compare the CLI output to central differences at regular points."""
import ast
import math
import operator
import subprocess
import sys

functions = {name: getattr(math, name) for name in
             "sqrt exp sin cos tan sinh cosh tanh asin acos atan".split()}
functions.update(ln=math.log, log=math.log10, cot=lambda x: 1/math.tan(x),
                 coth=lambda x: 1/math.tanh(x), acot=lambda x: math.atan2(1, x))
ops = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul,
       ast.Div: operator.truediv, ast.Pow: operator.pow}


def value(node, x):
    if isinstance(node, ast.Constant):
        return node.value
    if isinstance(node, ast.Name):
        return x[node.id]
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
        return -value(node.operand, x)
    if isinstance(node, ast.Call):
        return functions[node.func.id](value(node.args[0], x))
    return ops[type(node.op)](value(node.left, x), value(node.right, x))


def parse(text):
    return ast.parse(text.replace("^", "**"), mode="eval").body


expressions = [f"{name}(x^2)" for name in functions]
expressions += ["x^x", "2^x", "x^-3", "(x+2)/(x-1)", "sin(x)*ln(x)", "x^3+2*x-5"]
expressions += ["x*x*x", "3*x^2+2*x^2", "(2*x)*(3*x)", "sin(x)^2+cos(x)^2",
                "x^2*x^3", "(x^2)^3", "-(-sin(x))", "cos(x)-2*cos(x)"]
for expr in expressions:
    result = subprocess.check_output([sys.argv[1], "-e", expr], text=True).strip()
    original, derivative = parse(expr), parse(result)
    for point in (0.35, 0.6, 0.85):
        h = 1e-6
        expected = (value(original, {"x": point+h}) - value(original, {"x": point-h}))/(2*h)
        actual = value(derivative, {"x": point})
        if not math.isclose(expected, actual, abs_tol=1e-7, rel_tol=1e-7):
            raise ValueError((expr, result, point, expected, actual))

for expr in ("x^y", "sin(x*y)+x^2*y", "x/y", "(x+y)^(x*y)", "ln(x+y)", "x*sqrt(y)"):
    for variable in ("x", "y"):
        result = subprocess.check_output([sys.argv[1], "--var", variable, "-e", expr],
                                         text=True).strip()
        original, derivative = parse(expr), parse(result)
        for x, y in ((0.4, 1.3), (1.15, 2.3), (2.1, 0.5)):
            point = {"x": x, "y": y}
            h = 1e-6
            plus = dict(point, **{variable: point[variable] + h})
            minus = dict(point, **{variable: point[variable] - h})
            expected = (value(original, plus) - value(original, minus))/(2*h)
            actual = value(derivative, point)
            if not math.isclose(expected, actual, abs_tol=1e-7, rel_tol=1e-7):
                raise ValueError((expr, variable, result, point, expected, actual))
