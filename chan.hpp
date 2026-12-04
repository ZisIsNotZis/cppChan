#ifndef PIPE_H
#define PIPE_H
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>
template<class A,int N=65536/sizeof(A)+1> struct chan{
	void operator<<(const A& a){push(a);}
	void operator<<(A&& a){push(std::move(a));}
	bool operator>>(A& a){
		{
			std::unique_lock<std::mutex> l(m);
			empty.wait(l,[&]{return eof||i!=next(j);});
			const std::size_t t=next(j);
			if(i==t)return false;
			a=std::move(d[t]);
			j=t;
		}
		full.notify_one();
		return true;
	}
	void end(){
		{
			std::lock_guard<std::mutex> l(m);
			eof=true;
		}
		empty.notify_all();
		full.notify_all();
	}
	std::mutex m;
	std::condition_variable full,empty;
	A d[N];
	bool eof=false;
	std::size_t i=0,j=N-1; // Next write, last read; one slot is reserved.
private:
	static std::size_t next(std::size_t index){return ++index==N?0:index;}
	template<class B> void push(B&& a){
		{
			std::unique_lock<std::mutex> l(m);
			full.wait(l,[&]{return eof||i!=j;});
			if(eof)return;
			d[i]=std::forward<B>(a);
			i=next(i);
		}
		empty.notify_one();
	}
};
template<class A> struct chan<A,0>{
	void operator<<(A&& a){
		{
			std::unique_lock<std::mutex> l(m);
			if(d)full.wait(l);
			d=&a;
			now.wait(l);
		}
		empty.notify_one();
	}
	bool operator>>(A& a){
		if(eof&&!d)return false;
		{
			std::unique_lock<std::mutex> l(m);
			if(!d)empty.wait(l);
			std::swap(*d,a);
			d=0;
		}
		if(eof&&!d)return false;
		full.notify_one();
		now.notify_one();
		return true;
	}
	void end(){
		eof=true;
		empty.notify_all();
	}
	std::mutex m;
	std::condition_variable full,empty,now;
	A *d;
	bool eof=false;
};
template<class A> struct pipE{
	pipE(){}
	pipE(pipE<A>&& a){
		p=a.p;
		a.p=0;
		t=std::move(a.t);
	}
	template<class B> pipE<B> operator|(void(*f)(A&,B&)){
		pipE<B> P;
		P.p=new B;
		t=std::thread(f,std::ref(*p),std::ref(*P.p));
		return P;
	}
	~pipE(){
		try{t.join();}catch(std::system_error){};
		delete p;
	}
	A *p=0;
	std::thread t;
};
pipE<chan<int,0>> pipe;
#endif
