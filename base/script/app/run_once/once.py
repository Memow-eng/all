



class run_once:
    _executed = {}

    @staticmethod
    def run(id, func):
        if id not in run_once._executed:
            func()
            run_once._executed[id] = True

    @staticmethod
    def clear(id):
        run_once._executed.pop(id, None)
