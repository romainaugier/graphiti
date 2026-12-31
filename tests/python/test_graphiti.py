# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2025 - Present Romain Augier
# All rights reserved.

import re

import pytest

import graphiti


def make_loop_graph() -> graphiti.Graph:
    graph = graphiti.Graph()
    entry = graph.add_node("entry")
    header = graph.add_node("loop.header")
    body = graph.add_node("loop.body")
    exit_ = graph.add_node("exit")

    graph.connect(entry, header)
    graph.connect(header, body)
    graph.connect(header, exit_)
    graph.connect(body, body)
    graph.connect(body, header)

    return graph


def test_version() -> None:
    assert re.fullmatch(r"\d+\.\d+\.\d+", graphiti.__version__)


def test_render_contains_nodes() -> None:
    text = make_loop_graph().render()

    for name in ("entry", "loop.header", "loop.body", "exit"):
        assert name in text


def test_back_edges_use_regular_ports() -> None:
    graph = graphiti.Graph()
    first = graph.add_node("first")
    last = graph.add_node("last")

    graph.connect(first, last)
    graph.connect(last, first)
    graph.connect(last, last)

    top_down = graph.render()
    left_right = graph.render(graphiti.Options(direction=graphiti.Direction.LEFT_RIGHT))

    assert "^" not in top_down
    assert top_down.count("v") == 3
    assert "<" not in left_right
    assert left_right.count(">") == 3


def test_left_right() -> None:
    graph = make_loop_graph()
    top_down = graph.render()
    left_right = graph.render(graphiti.Options(direction=graphiti.Direction.LEFT_RIGHT))

    assert ">" in left_right
    assert left_right != top_down


def test_options() -> None:
    options = graphiti.Options(max_width=4, alignment=graphiti.Align.LEFT)
    options.y_spacing = 1

    assert options.max_width == 4
    assert options.y_spacing == 1
    assert options.direction == graphiti.Direction.TOP_DOWN
    assert "max_width=4" in repr(options)

    graph = graphiti.Graph()
    graph.add_node("wrapped content")

    assert "wrap" in graph.render(options)
    assert "wrapped content" not in graph.render(options)


def test_counts_and_errors() -> None:
    graph = make_loop_graph()

    assert len(graph) == 4
    assert graph.num_nodes == 4
    assert graph.num_edges == 5

    with pytest.raises(IndexError):
        graph.connect(0, 42)


def test_empty_graph() -> None:
    assert graphiti.Graph().render() == ""


def test_show_falls_back_to_print(capsys: pytest.CaptureFixture[str]) -> None:
    graph = make_loop_graph()
    graph.show()

    assert capsys.readouterr().out == graph.render()


def test_large_graph() -> None:
    graph = graphiti.Graph()
    ids = [graph.add_node(f"node {i}") for i in range(500)]

    for i in range(1, len(ids)):
        graph.connect(ids[(i * 7919) % i], ids[i])

    assert "node 499" in str(graph)
