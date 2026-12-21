"""Compare the CLI output to central differences at regular points."""
import ast
import math
import operator
import subprocess
import sys

functions = {name: getattr(math, name) for name in
             "sqrt sin cos tan sinh cosh tanh asin acos atan".split()}
functions.update(ln=math.log, log=math.log10, cot=lambda x: 1/math.tan(x),
                 coth=lambda x: 1/math.tanh(x), acot=lambda x: math.atan2(1, x))
ops = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul,
       ast.Div: operator.truediv, ast.Pow: operator.pow}


def value(node, x):
    if isinstance(node, ast.Constant):
        return node.value
    if isinstance(node, ast.Name) and node.id == "x":
        return x
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
        return -value(node.operand, x)
    if isinstance(node, ast.Call):
        return functions[node.func.id](value(node.args[0], x))
    return ops[type(node.op)](value(node.left, x), value(node.right, x))


def parse(text):
    return ast.parse(text.replace("^", "**"), mode="eval").body


expressions = [f"{name}(x^2)" for name in functions]
expressions += ["x^x", "2^x", "x^-3", "(x+2)/(x-1)", "sin(x)*ln(x)", "x^3+2*x-5"]
for expr in expressions:
    result = subprocess.check_output([sys.argv[1], "-e", expr], text=True).strip()
    original, derivative = parse(expr), parse(result)
    for point in (0.35, 0.6, 0.85):
        h = 1e-6
        expected = (value(original, point+h) - value(original, point-h))/(2*h)
        actual = value(derivative, point)
        if not math.isclose(expected, actual, abs_tol=1e-7, rel_tol=1e-7):
            raise ValueError((expr, result, point, expected, actual))
